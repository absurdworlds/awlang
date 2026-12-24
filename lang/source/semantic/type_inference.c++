#include "type_inference.h"

#include "aw/script/ast/middle/module.h"
#include <aw/script/diag/error_t.h>
#include <aw/script/utility/location_guard.h>

#include <aw/algorithm/in.h>

#include <aw/ranges/paired.h>

namespace aw::script {
using namespace middle;

bool is_logical_operation(ir::binary_operator op)
{
	using enum ir::binary_operator;
	return in(op, logical_and, logical_or);
}

bool is_comparison(ir::binary_operator op)
{
	using enum ir::binary_operator;
	return in(op, less, less_equal, greater, greater_equal, equal, not_equal);
}

bool is_number(ir::type* type)
{
	return std::holds_alternative<ir::integer_type>(type->kind) ||
	       std::holds_alternative<ir::fp_type>(type->kind);
}

//! Types can have different names, or come from different modules
bool is_same_type(const ir::type* a, const ir::type* b)
{
	if (a == b)
		return true;
	if (!a || !b || a->kind.index() != b->kind.index())
		return false;

	if (auto* lhs = get_if<ir::integer_type>(&a->kind)) {
		auto* rhs = get_if<ir::integer_type>(&b->kind);
		return lhs->size == rhs->size && lhs->is_signed == rhs->is_signed;
	}
	if (auto* lhs = get_if<ir::fp_type>(&a->kind))
		return lhs->size == get_if<ir::fp_type>(&b->kind)->size;
	if (auto* lhs = get_if<ir::pointer_type>(&a->kind))
		return is_same_type(lhs->base_type, get_if<ir::pointer_type>(&b->kind)->base_type);
	if (auto* lhs = get_if<ir::reference_type>(&a->kind))
		return is_same_type(lhs->base_type, get_if<ir::reference_type>(&b->kind)->base_type);
	if (auto* lhs = get_if<ir::array_type>(&a->kind)) {
		auto* rhs = get_if<ir::array_type>(&b->kind);
		return lhs->size == rhs->size && is_same_type(lhs->base_type, rhs->base_type);
	}
	if (auto* lhs = get_if<ir::struct_type>(&a->kind))
		return lhs->decl == get_if<ir::struct_type>(&b->kind)->decl;

	return a->name == b->name;
}

//! Check if a value of type \a from can be used where \a to is expected
bool is_convertible(const ir::type* to, const ir::type* from)
{
	if (is_same_type(to, from))
		return true;

	if (auto* ptr = get_if<ir::pointer_type>(&to->kind)) {
		if (from->name == "string_literal")
			return to->name == "u8*";
		if (auto* ref = get_if<ir::reference_type>(&from->kind))
			return is_same_type(ptr->base_type, ref->base_type);
	}

	// An array can be initialized with a shorter one
	if (auto* to_arr = get_if<ir::array_type>(&to->kind)) {
		auto* from_arr = get_if<ir::array_type>(&from->kind);
		return from_arr &&
			is_same_type(to_arr->base_type, from_arr->base_type) &&
			(!to_arr->size || !from_arr->size || *from_arr->size <= *to_arr->size);
	}

	return false;
}

struct type_inference_visitor
{
	context& ctx;
	diagnostics_engine& diag;
	location loc; // Location of the current expression

	auto common_type(ir::type* a, ir::type* b) -> ir::type*
	{
		if (!a || !b)
			return nullptr;

		if (!is_same_type(a, b)) {
			// TODO: add convesion tables for types
			if (a->name == "u8*" && b->name == "string_literal")
				return a;
			if (a->name == "string_literal" && b->name == "u8*")
				return b;
			if (is_number(a) && b->name == "numeric_literal")
				return a;
			if (a->name == "numeric_literal" && is_number(b))
				return b;
			return error(diag, diagnostic_id::type_mismathch, loc, a->name, b->name);
		}

		return a;
	}

	auto common_type(expression& lhs, expression& rhs) -> type_hint
	{
		auto lhs_type = infer_type(lhs);
		auto rhs_type = infer_type(rhs);

		// If both sides are literals, then the type depends on the context
		const bool is_ambiguous = lhs_type.is_ambiguous && rhs_type.is_ambiguous;

		if (rhs_type.is_ambiguous)
			rhs_type = propagate_type(lhs_type, rhs);
		if (lhs_type.is_ambiguous)
			lhs_type = propagate_type(rhs_type, lhs);

		return { common_type(lhs_type.type, rhs_type.type), is_ambiguous };
	}


	//! Infer type of the expression, and check that it can be used where \a type is expected
	void check_type(ir::type* type, expression& expr)
	{
		auto hint = infer_type(expr);
		if (hint.is_ambiguous) {
			propagate_type(type, expr);
			return;
		}

		if (type && !is_convertible(type, hint.type))
			error(diag, diagnostic_id::type_mismathch, expr.loc, type->name, hint.type->name);
	}

	//! Type of a literal when there's nothing else to infer it from
	auto default_type(ir::type* type) -> ir::type*
	{
		if (type && type->name == "numeric_literal")
			return ctx.find_type("isize");
		if (type && type->name == "float_literal")
			return ctx.find_type("f64");
		return type;
	}

	auto infer_type(expression& expr) -> type_hint
	{
		location_guard _(loc, expr.loc);

		auto expr_visitor = [this] (auto& expr) -> type_hint
		{
			return infer_type(expr);
		};

		auto hint = std::visit(expr_visitor, expr);

		expr.type = hint.type;

		return hint;
	}

	auto infer_type(cast_expression& expr) -> type_hint
	{
		auto from_type = infer_type(*expr.lhs);
		if (from_type.is_ambiguous) {
			// Other types can't be represented by a literal, so convert it instead
			const bool is_literal_type = is_number(expr.to_type) ||
				get_if<ir::pointer_type>(&expr.to_type->kind);
			propagate_type(is_literal_type ? expr.to_type : default_type(from_type), *expr.lhs);
		}
		return expr.to_type;
	}

	auto infer_type(unary_expression& expr) -> type_hint
	{
		auto hint = infer_type(*expr.lhs);
		if (expr.op == ir::unary_operator::logical_not) {
			if (hint.is_ambiguous)
				propagate_type(default_type(hint), *expr.lhs);
			return ctx.find_type("bool");
		}
		if (!hint.type)
			return hint;
		if (expr.op == ir::unary_operator::reference)
			return ctx.add_type(ir::type{
				.name = hint.type->name + "&",
				.kind = ir::reference_type{
					.base_type = hint.type,
					.is_mutable = false,
				},
			});
		return hint;
	}

	auto infer_type(binary_expression& expr) -> type_hint
	{
		if (is_logical_operation(expr.op)) {
			auto* bool_type = ctx.find_type("bool");
			check_type(bool_type, *expr.lhs);
			check_type(bool_type, *expr.rhs);
			return bool_type;
		}

		if (expr.op == ir::binary_operator::assignment) {
			auto lhs_type = infer_type(*expr.lhs);
			check_type(lhs_type, *expr.rhs);
			return lhs_type;
		}

		auto hint = common_type(*expr.lhs, *expr.rhs);
		if (is_comparison(expr.op)) {
			if (hint.is_ambiguous) {
				propagate_type(default_type(hint), *expr.lhs);
				propagate_type(default_type(hint), *expr.rhs);
			}
			return ctx.find_type("bool");
		}
		return hint;
	}

	auto infer_type(call_expression& expr) -> type_hint
	{
		if (!expr.func)
			return nullptr;

		auto& params = expr.func->args;

		for (const auto& [expr, param] : aw::paired(expr.args, params))
			check_type(param->type, expr);

		for (size_t i = params.size(), e = expr.args.size(); i<e; ++i) {
			auto hint = infer_type(expr.args[i]);
			if (hint.is_ambiguous)
				propagate_type(default_type(hint), expr.args[i]);
		}

		return expr.func->return_type;
	}

	auto infer_type(field_expression& expr) -> type_hint
	{
		if (!expr.type) {
			auto hint = infer_type(*expr.lhs);
			if (!hint) {
				error(diag, diagnostic_id::is_not_a_struct_type, loc);
				return nullptr;
			}

			expr.type = get_if<ir::struct_type>(&hint.type->kind);
			if (!expr.type) {
				error(diag, diagnostic_id::is_not_a_struct_type, loc);
				return nullptr;
			}
		}

		auto* type = expr.type;
		if (auto* field = type->find_field(expr.name))
			return field->type;

		error(diag, diagnostic_id::no_such_field, loc, type->decl->name, expr.name);
		return nullptr;
	}

	auto infer_type(subscript_expression& expr) -> type_hint
	{
		for (auto& arg : expr.args) {
			auto hint = infer_type(arg);
			if (hint.is_ambiguous)
				propagate_type(ctx.find_type("isize"), arg);
		}

		auto hint = infer_type(*expr.lhs);
		if (hint) {
			if (auto arr_type = get_if<ir::array_type>(&hint.type->kind))
				return arr_type->base_type;
		}
		return nullptr;
	}

	auto infer_type(if_expression& expr) -> type_hint
	{
		check_type(ctx.find_type("bool"), *expr.if_expr);
		if (!expr.else_body)
			return ctx.find_type("void");
		return common_type(*expr.if_body, *expr.else_body);
	}

	auto infer_type(value_expression& expr) -> type_hint
	{
		if (auto var = expr.ref)
			return var->type;
		return nullptr;
	}

	auto infer_type(numeric_literal& expr) -> type_hint
	{
		auto* literal_type = ctx.find_type("numeric_literal");
		if (expr.type && expr.type != literal_type)
			return expr.type;
		return { literal_type, true };
	}

	auto infer_type(float_literal& expr) -> type_hint
	{
		auto* literal_type = ctx.find_type("float_literal");
		if (expr.type && expr.type != literal_type)
			return expr.type;
		return { literal_type, true };
	}

	auto infer_type(bool_literal& /*expr*/) -> type_hint
	{
		return ctx.find_type("bool");
	}

	auto infer_type(string_literal& /*expr*/) -> type_hint
	{
		return ctx.find_type("string_literal");
	}

	// Types of the fields are checked later, when the type of the literal is known
	auto infer_type(list_literal& /*expr*/) -> type_hint
	{
		return nullptr;
	}

	auto infer_type(numbered_list_literal& /*expr*/) -> type_hint
	{
		return nullptr;
	}

	auto infer_type(struct_literal& /*expr*/) -> type_hint
	{
		return nullptr;
	}

	auto propagate_type(ir::type* type, expression& expr) -> ir::type*
	{
		if (!type)
			return expr.type;

		// Type mismatch was already reported by infer_type
		if (!expr.type && get_if<binary_expression>(&expr))
			return nullptr;

		location_guard _(loc, expr.loc);

		auto expr_visitor = [this, type] (auto& expr) -> ir::type*
		{
			return propagate_type(type, expr);
		};

		auto res = std::visit(expr_visitor, expr);
		if (res)
			expr.type = res;

		return expr.type;
	}

	auto propagate_type(ir::type* /*type*/, cast_expression& expr) -> ir::type*
	{
		return expr.to_type;
	}

	auto propagate_type(ir::type* type, unary_expression& expr) -> ir::type*
	{
		return propagate_type(type, *expr.lhs);
	}

	auto propagate_type(ir::type* type, if_expression& expr) -> ir::type*
	{
		auto* lhs = propagate_type(type, *expr.if_body);
		if (!expr.else_body)
			return ctx.find_type("void");
		auto* rhs = propagate_type(type, *expr.else_body);
		return common_type(lhs, rhs);
	}

	auto propagate_type(ir::type* type, binary_expression& expr) -> ir::type*
	{
		auto* lhs = propagate_type(type, *expr.lhs);
		auto* rhs = propagate_type(type, *expr.rhs);
		return common_type(lhs, rhs);
	}

	auto propagate_type(ir::type* type, call_expression& expr) -> ir::type*
	{
		return nullptr;
	}

	auto propagate_type(ir::type* type, subscript_expression& expr) -> ir::type*
	{
		return nullptr;
	}

	auto propagate_type(ir::type* type, field_expression& expr) -> ir::type*
	{
		return nullptr;
	}

	auto propagate_type(ir::type* type, value_expression& expr) -> ir::type*
	{
		return nullptr;
	}

	auto propagate_type(ir::type* type, bool_literal& expr) -> ir::type*
	{
		return nullptr;
	}

	auto propagate_type(ir::type* type, string_literal& expr) -> ir::type*
	{
		return nullptr;
	}

	auto propagate_type(ir::type* type, float_literal& expr) -> ir::type*
	{
		if (!get_if<ir::fp_type>(&type->kind) && type->name != "float_literal")
			return error(diag, diagnostic_id::type_mismathch, loc, type->name, std::string("float_literal"));

		return (expr.type = type);
	}

	auto propagate_type(ir::type* type, numeric_literal& expr) -> ir::type*
	{
		// Only a literal `0` may stand in for a null pointer; any other
		// integer literal assigned to a pointer type is a real mismatch.
		if (get_if<ir::pointer_type>(&type->kind) && expr.value != "0")
			return error(diag, diagnostic_id::type_mismathch, loc, type->name, std::string("numeric_literal"));

		if (!is_number(type) && !get_if<ir::pointer_type>(&type->kind) && type->name != "numeric_literal")
			return error(diag, diagnostic_id::type_mismathch, loc, type->name, std::string("numeric_literal"));

		return (expr.type = type);
	}

	auto propagate_type(ir::type* type, list_literal& expr) -> ir::type*
	{
		assert(type);
		if (expr.type) // TODO: check if same
			return nullptr;

		expr.type = type;
		if (auto arr_type = get_if<ir::array_type>(&type->kind)) {
			for (auto& field : expr.fields)
				check_type(arr_type->base_type, field);
		} else if (auto struct_type = get_if<ir::struct_type>(&type->kind)) {
			auto pairs = paired(struct_type->fields, expr.fields);
			for (auto [struct_field, field] : pairs)
				check_type(struct_field.type, field);
		} else {
			return error(diag, diagnostic_id::type_mismathch, loc, type->name, std::string("initializer list"));
		}

		return expr.type;
	}

	auto propagate_type(ir::type* type, numbered_list_literal& expr) -> ir::type*
	{
		assert(type);
		if (expr.type) // TODO: check if same
			return nullptr;

		auto arr_type = get_if<ir::array_type>(&type->kind);
		if (!arr_type) {
			error(diag, diagnostic_id::is_not_an_array_type, loc, type->name);
			return nullptr;
		}

		expr.type = type;

		for (auto& field : expr.fields) {
			check_type(arr_type->base_type, *field.value);
		}

		return expr.type;
	}

	auto propagate_type(ir::type* type, struct_literal& expr) -> ir::type*
	{
		assert(type);
		if (expr.type) // TODO: check if same
			return nullptr;

		expr.type = get_if<ir::struct_type>(&type->kind);
		if (!expr.type) {
			error(diag, diagnostic_id::is_not_a_struct_type, loc, type->name);
			return nullptr;
		}

		auto& struct_type = *expr.type;

		for (auto& field : expr.fields) {
			auto* struct_field = struct_type.find_field(field.name);
			if (!struct_field) {
				error(diag, diagnostic_id::no_such_field, field.loc, type->name, field.name);
				continue;
			}

			check_type(struct_field->type, *field.value);
		}

		return type;
	}


};

void infer_types(context& ctx, diagnostics_engine& diag, middle::module& mod)
{


}

auto infer_type(context& ctx, diagnostics_engine& diag, middle::expression& expr) -> type_hint
{
	type_inference_visitor visitor{ .ctx = ctx, .diag = diag };
	return visitor.infer_type(expr);
}

void check_type(context& ctx, diagnostics_engine& diag, ir::type* type, middle::expression& expr)
{
	type_inference_visitor visitor{ .ctx = ctx, .diag = diag };
	visitor.check_type(type, expr);
}

auto propagate_type(context& ctx, diagnostics_engine& diag, ir::type* type, middle::expression& expr) -> ir::type*
{
	type_inference_visitor visitor{ .ctx = ctx, .diag = diag };
	return visitor.propagate_type(type, expr);
}

} // namespace aw::script
