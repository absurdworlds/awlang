#include <aw/script/diag/diagnostics_engine.h>

#include <aw/script/lexer/source_manager.h>

#include <algorithm>
#include <iostream> //temporary

namespace aw::script {

struct source_position {
	size_t line = 0;
	size_t column = 0;
};

source_position count_lines(const char* begin, const char* end, ptrdiff_t offset)
{
	assert(offset <= end - begin);
	const auto last = std::min(begin + offset, end);

	size_t row = 1;
	auto line_start = begin;

	for (auto pos = begin; pos < last; ++pos) {
		if (*pos == '\n') {
			line_start = pos + 1;
			++row;
		}
	}

	size_t column = last - line_start + 1;

	return {row, column};
}

source_position count_lines(const source_buffer& buffer, ptrdiff_t offset)
{
	return count_lines(std::begin(buffer), std::end(buffer), offset);
}

void diagnostics_engine::report(diagnostic diag)
{
	++n_errors;

	array_view<std::string> args(diag.args);
	auto msg = aw::string::compose_v(diag_message_template(diag.id), args);

	if (auto buffer = srcman->get_buffer(diag.loc.file_id)) {
		auto pos = count_lines(*buffer, diag.loc.pos);
		if (!buffer->file_path().empty())
			std::cerr << buffer->file_path().string() << ":";
		std::cerr << pos.line << ":" << pos.column << ": ";
	}

	std::cerr << "error: " << msg << "\n";
}

} // namespace aw::script
