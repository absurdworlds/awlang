#include "context.h"
#include "convert_to_middle.h"
#include "type_inference.h"
#include "resolve_references.h"

#include "aw/script/semantic/module_tree.h"
#include "aw/script/semantic/semantic_analyzer.h"
#include "aw/script/semantic/dependency_resolver.h"

#include <aw/script/semantic/scope.h>
#include <aw/script/utility/location_guard.h>
#include <aw/script/utility/wrap.h>

#include <aw/script/diag/error_t.h>

#include <aw/ranges/paired.h>
#include <aw/ranges/ipairs.h>

#include <algorithm>

namespace aw::script {
semantic_analyzer::semantic_analyzer(diagnostics_engine& diag)
	: diag(diag)
{
}

// Overview:
// 1. Load imports
// 2. Prepare the symbol table
// 3. Resolve references
// 4. Infer and check types
// 5. Resolve overloaded operators and functions

auto semantic_analyzer::lower(const module_tree& mtree, const ast::module& in_mod) -> middle::module
{
	context ctx;

	for (const auto& type : mtree.preamble.types)
	{
		ctx.default_scope.add_type(type->name, type.get());
	}

	// TODO
	std::vector<std::string> temp_tnames;
	auto deps = get_module_dependencies(diag, in_mod);
	for (auto& dep : deps)
	{
		auto mod = mtree.find_module(dep.module_id);
		if (!mod)
			continue;
		for (const auto& type : mod->types) {
			// TODO
			temp_tnames.push_back(mod->name + "::" + type->name);
			ctx.default_scope.add_type(temp_tnames.back(), type.get());
		}
	}

	middle::module mod = convert_to_middle(ctx, diag, in_mod);

	for (const auto& decl : mod.decls)
	{
		auto* decl_ptr = decl.get();
		if (auto* decl = std::get_if<middle::variable>(decl_ptr))
			ctx.current_scope()->add_symbol(decl->name, decl);
		if (auto* decl = std::get_if<middle::function>(decl_ptr))
			ctx.current_scope()->add_symbol(decl->name, decl);
		//if (auto decl = std::get_if<middle::struct_decl>(decl_ptr)>)
	}

	resolve_references(mtree, ctx, diag, mod);


	for (const auto& decl_ptr : mod.decls)
	{
		visit(ctx, *decl_ptr);
	}

	// TODO: store them directly in the module instead of moving after the fact
	for (auto& ty : ctx.types)
		mod.types.push_back(std::move(ty));

	return mod;
}

/*
 * Declarations
 */
void semantic_analyzer::visit(context& ctx, middle::declaration& decl)
{
	auto ast_visitor = [this, &ctx] (auto& decl)
	{
		return visit(ctx, decl);
	};

	return std::visit(ast_visitor, decl);
}

static bool always_returns(const middle::statement& stmt)
{
	if (std::holds_alternative<middle::return_statement>(stmt))
		return true;
	if (auto* block = std::get_if<middle::statement_block>(&stmt))
		return std::any_of(block->begin(), block->end(), always_returns);
	if (auto* cond = std::get_if<middle::if_else_statement>(&stmt))
		return cond->if_body && cond->else_body &&
			always_returns(*cond->if_body) &&
			always_returns(*cond->else_body);
	return false;
}

//! Value of the last expression is returned implicitly
static auto implicit_return_value(middle::statement& stmt) -> middle::expression*
{
	if (auto* block = std::get_if<middle::statement_block>(&stmt))
		return block->empty() ? nullptr : implicit_return_value(block->back());
	return std::get_if<middle::expression>(&stmt);
}

void semantic_analyzer::check_return(context& ctx, middle::function& func)
{
	if (func.return_type->name == "void" || always_returns(*func.body))
		return;

	auto* value = implicit_return_value(*func.body);
	// Type is not known if there was an error, or if it's an initializer list
	if (value && (!value->type || value->type->name != "void")) {
		// Checking the expression again would repeat the errors that are inside of it
		if (!diag.has_error())
			check_type(ctx, diag, func.return_type, *value);
	} else {
		error(diag, diagnostic_id::missing_return, func.loc, func.name, func.return_type->name);
	}
}

void semantic_analyzer::visit(context& ctx, middle::function& func)
{
	for (auto& var : func.args)
	{
		visit(ctx, *var);
	}

	if (func.body) {
		ctx.push_scope();
		ctx.current_scope()->add_symbol("$func", &func); // hack!

		if (func.is_variadic) {
			using namespace std::string_view_literals;
			error(diag, diagnostic_id::not_implemented_yet, func.loc, "variadic functions"sv);
			return;
		}

		visit_stmt(ctx, *func.body);
		check_return(ctx, func);

		ctx.pop_scope();
	}
}

void infer_array_size(middle::variable& var)
{
	auto arr = get_if<ir::array_type>(&var.type->kind);
	if (!arr)
		return;
	if (arr->size.has_value())
		return;
	if (auto init = get_if<middle::list_literal>(var.value.get()))
	{
		arr->size = init->fields.size();
	}
}

void semantic_analyzer::visit(context& ctx, middle::variable& var)
{
	if (var.value) {
		if (var.type) {
			check_type(ctx, diag, var.type, *var.value);
		} else {
			auto hint = infer_type(ctx, diag, *var.value);
			if (!hint.type) {
				if (!diag.has_error())
					error(diag, diagnostic_id::initializer_requires_a_type, var.loc, var.name);
				return;
			}

			if (hint.type->name == "numeric_literal")
				var.type = ctx.find_type("isize");
			else if (hint.type->name == "float_literal")
				var.type = ctx.find_type("f64");
			else
				var.type = hint.type;

			if (hint.is_ambiguous)
				propagate_type(ctx, diag, var.type, *var.value);
		}

		visit_expr(ctx, *var.value);
		infer_array_size(var);
	}
}

void semantic_analyzer::visit(context& ctx, middle::struct_decl& decl)
{
	ir::struct_type type{
		.decl = &decl
	};

	type.fields.resize(decl.members.size());

	ctx.push_scope();
	for (auto [i,field] : ipairs(decl.members)) {
		visit(ctx, *field);
		type.fields[i] = ir::struct_type::field{
			.name = field->name,
			.type = field->type,
			.init = field->value.get(),
		};
		type.field_map[field->name] = i;
	}
	ctx.pop_scope();

	ctx.add_type(ir::type{ decl.name, std::move(type) });
}

/*
 * Statements
 */
void semantic_analyzer::visit_stmt(context& ctx, middle::statement& in_stmt)
{
	auto stmt_visitor = [this, &ctx] (auto& stmt)
	{
		return visit_stmt(ctx, stmt);
	};
	std::visit(stmt_visitor, in_stmt);
}

void semantic_analyzer::visit_stmt(context& ctx, middle::decl_statement& in_stmt)
{
	visit(ctx, *in_stmt.decl);
}

void semantic_analyzer::visit_stmt(context& ctx, middle::statement_block& in_block)
{
	ctx.push_scope();
	for (auto& stmt : in_block)
	{
		visit_stmt(ctx, stmt);
	}
	ctx.pop_scope();
}

void semantic_analyzer::visit_stmt(context& ctx, middle::if_else_statement& stmt)
{
	if (stmt.if_expr) {
		check_type(ctx, diag, ctx.find_type("bool"), *stmt.if_expr);
		visit_expr(ctx, *stmt.if_expr);
	}
	if (stmt.if_body)
		visit_stmt(ctx, *stmt.if_body);
	if (stmt.else_body)
		visit_stmt(ctx, *stmt.else_body);
}

void semantic_analyzer::visit_stmt(context &ctx, middle::while_statement& stmt)
{
	if (stmt.cond_expr) {
		check_type(ctx, diag, ctx.find_type("bool"), *stmt.cond_expr);
		visit_expr(ctx, *stmt.cond_expr);
	}
	if (stmt.loop_body)
		visit_stmt(ctx, *stmt.loop_body);
}

void semantic_analyzer::visit_stmt(context& ctx, middle::return_statement& stmt)
{
	auto func = ctx.current_scope()->find_func("$func");
	assert(func);

	if (stmt.value) {
		check_type(ctx, diag, func->return_type, *stmt.value);
		visit_expr(ctx, *stmt.value);
	} else if (func->return_type->name != "void") {
		error(diag, diagnostic_id::missing_return, stmt.loc, func->name, func->return_type->name);
	}
}

void semantic_analyzer::visit_stmt(context& ctx, middle::empty_statement& /*stmt*/)
{
}

void semantic_analyzer::visit_stmt(context& ctx, middle::expression& expr)
{
	if (!expr.type)
		expr.type = infer_type(ctx, diag, expr);
	assert(expr.type || diag.has_error());
	visit_expr(ctx, expr);
}

/*
 * Expressions
 */
auto convert_to_fp(ir::binary_operator op) -> ir::binary_operator
{
	switch(op) {
		using enum ir::binary_operator;
	case plus:
		return plus_fp;
	case minus:
		return minus_fp;
	case multiply:
		return multiply_fp;
	case divide:
		return divide_fp;
	case modulo:
		return modulo_fp;
	case less:
		return less_fp;
	case greater:
		return greater_fp;
	case less_equal:
		return less_equal_fp;
	case greater_equal:
		return greater_equal_fp;
	case equal:
		return equal_fp;
	case not_equal:
		return not_equal_fp;
	default:
		return op;
	}
}

auto convert_to_uint(ir::binary_operator op) -> ir::binary_operator
{
	switch(op) {
		using enum ir::binary_operator;
	case divide:
		return divide_unsigned;
	case shift_right:
		return shift_right_unsigned;
	case less:
		return less_unsigned;
	case greater:
		return greater_unsigned;
	case less_equal:
		return less_equal_unsigned;
	case greater_equal:
		return greater_equal_unsigned;
	default:
		return op;
	}
}

void visit_op(context& ctx, ir::type* type, ir::binary_operator& op)
{
	if (!type)
		return;

	if (auto* fp = std::get_if<ir::fp_type>(&type->kind)) {
		op = convert_to_fp(op);
		return;
	}

	if (auto* integer = std::get_if<ir::integer_type>(&type->kind)) {
		if (!integer->is_signed)
			op = convert_to_uint(op);
		return;
	}
}

void visit_op(context& ctx, ir::type* ty, ir::unary_operator& op)
{
	if (!ty)
		return;

	if (auto* fp = std::get_if<ir::fp_type>(&ty->kind)) {
		if (op == ir::unary_operator::minus)
			op = ir::unary_operator::minus_fp;
		return;
	}
}

void semantic_analyzer::visit_expr(context& ctx, middle::expression& expr)
{
	location_guard _(loc, expr.loc);

	auto expr_visitor = [this, &ctx] (auto& expr)
	{
		return visit_expr(ctx, expr);
	};

	if (auto bin_expr = get_if<middle::binary_expression>(&expr)) {
		// Type of the expression itself is always bool for comparisons
		visit_op(ctx, bin_expr->lhs->type, bin_expr->op);
	} else if (auto un_expr = get_if<middle::unary_expression>(&expr)) {
		visit_op(ctx, expr.type, un_expr->op);
	}

	std::visit(expr_visitor, expr);
}

void semantic_analyzer::visit_expr(context& ctx, middle::cast_expression& in_expr)
{
	visit_expr(ctx, *in_expr.lhs);
}

void semantic_analyzer::visit_expr(context& ctx, middle::unary_expression& in_expr)
{
	visit_expr(ctx, *in_expr.lhs);
}

void semantic_analyzer::visit_expr(context& ctx, middle::binary_expression& in_expr)
{
	visit_expr(ctx, *in_expr.lhs);
	visit_expr(ctx, *in_expr.rhs);
}

void semantic_analyzer::visit_expr(context& ctx, middle::call_expression& call)
{
	for (auto& arg : call.args)
		visit_expr(ctx, arg);

	if (call.func && !call.func->is_variadic) {
		const auto n_params = call.func->args.size();
		const auto n_args = call.args.size();
		if (n_params != n_args) {
			// TODO: distinguish "not enough" and "too many"
			error(diag, diagnostic_id::not_enough_arguments, loc,
				call.func_name, std::to_string(n_params), std::to_string(n_args));
		}
	}
}

void semantic_analyzer::visit_expr(context& ctx, middle::field_expression& expr)
{
	visit_expr(ctx, *expr.lhs);
}

void semantic_analyzer::visit_expr(context& ctx, middle::if_expression& in_expr)
{
	if (in_expr.if_expr)
		visit_expr(ctx, *in_expr.if_expr);
	if (in_expr.if_body)
		visit_expr(ctx, *in_expr.if_body);
	if (in_expr.else_body)
		visit_expr(ctx, *in_expr.else_body);
}

void semantic_analyzer::visit_expr(context& ctx, middle::value_expression& expr)
{
}

void semantic_analyzer::visit_expr(context& ctx, middle::subscript_expression& expr)
{
	visit_expr(ctx, *expr.lhs);
	for (auto& arg : expr.args)
		visit_expr(ctx, arg);
}

void semantic_analyzer::visit_expr(context& ctx, middle::struct_literal& expr)
{
	for (auto& field : expr.fields)
		visit_expr(ctx, *field.value);
}

void semantic_analyzer::visit_expr(context& ctx, middle::numbered_list_literal& expr)
{
	for (auto& field : expr.fields)
		visit_expr(ctx, *field.value);
}

void semantic_analyzer::visit_expr(context& ctx, middle::list_literal& expr)
{
	for (auto& field : expr.fields)
		visit_expr(ctx, field);
}


} // namespace aw::script
