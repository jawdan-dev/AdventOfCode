#include <common/common.h>

#define MAX_LINES_SIZE	 500
#define MAX_LINES_LENGTH 500
char lines[MAX_LINES_SIZE][MAX_LINES_LENGTH];
int line_count = 0;

typedef int64_t result_t;
typedef struct {
	result_t from, to;
	result_t height;
} ValueRange;

ValueRange ValueRange_new(result_t from, result_t to, result_t height) {
	return (ValueRange) {
		.from = from,
		.to = to,
		.height = height,
	};
}
bool ValueRange_is_broken(ValueRange* a) {
	return a->from > a->to;
}
void ValueRange_fix(ValueRange* a) {
	if (a->from <= a->to)
		return;
	result_t temp = a->from;
	a->from = a->to;
	a->to = temp;
}
bool ValueRange_is_overlapping(ValueRange* a, ValueRange* b) {
	return a->from <= b->to && b->from <= a->to;
}

ValueRange* values;
ValueRange* _next_values;
size_t value_count = 0, value_capacity = 0;
size_t _next_value_count = 0, _next_value_capacity = 0;

void sort_ranges() {
	bool sorted = false;
	ValueRange temp;
	while (!sorted) {
		sorted = true;
		for (size_t i = _next_value_count - 1; i > 0; i--) {
			if (_next_values[i - 1].from <= _next_values[i].from)
				continue;
			temp = _next_values[i - 1];

			_next_values[i - 1] = _next_values[i];
			_next_values[i] = temp;
			sorted = false;
		}
	}
}
size_t get_search_start(result_t low) {
	size_t left = 0, right = _next_value_count;
	while (left < right) {
		size_t m = (left + right) / 2;
		if (_next_values[m].from > low)
			right = m;
		else
			left = m + 1;
	}
	while (left > 0 && _next_values[left - 1].from >= low)
		left--;
	return left;
}
void add_range(ValueRange range) {
	if (ValueRange_is_broken(&range))
		return;

	for (size_t i = get_search_start(range.from); i < _next_value_count; i++) {
		if (range.to < _next_values[i].to)
			break;
		if (!ValueRange_is_overlapping(&_next_values[i], &range))
			continue;

		if (_next_values[i].from == range.from) {
			if (_next_values[i].to == range.to) {
				_next_values[i].height += range.height;
				return;
			}

			if (_next_values[i].to < range.to) {
				range.from = _next_values[i].to + 1;
				_next_values[i].height += range.height;
			} else {
				_next_values[i].from = range.to + 1;
				range.height += _next_values[i].height;
			}
		} else if (_next_values[i].to == range.to) {
			if (_next_values[i].from > range.from) {
				range.to = _next_values[i].from - 1;
				_next_values[i].height += range.height;
			} else {
				_next_values[i].to = range.from - 1;
				range.height += _next_values[i].height;
			}
		} else {
			ValueRange overlap = ValueRange_new(
				max(_next_values[i].from, range.from),
				min(_next_values[i].to, range.to),
				_next_values[i].height + range.height
			);

			if (_next_values[i].from < overlap.from) {
				_next_values[i].to = overlap.from - 1;
				range.from = overlap.to + 1;
			} else {
				range.to = overlap.from - 1;
				_next_values[i].from = overlap.to + 1;
			}

			add_range(overlap);
		}
	}

	expandMemory((void**)&_next_values, _next_value_count + 1, &_next_value_capacity, sizeof(*_next_values));
	_next_values[_next_value_count++] = range;

	sort_ranges();
}
void swap_ranges() {
	expandMemory((void**)&values, _next_value_count, &value_capacity, sizeof(*values));
	memcpy(values, _next_values, sizeof(*values) * _next_value_count);
	value_count = _next_value_count;
	_next_value_count = 0;
}
void merge_ranges() {
	for (size_t i = 0; i < value_count; i++) {
		size_t start_i = i;
		while (i + 1 < value_count && values[i].to + 1 == values[i + 1].from) {
			i++;
		}

		if (start_i != i)
			add_range(ValueRange_new(values[start_i].from, values[i].to, 1));
		else
			add_range(values[start_i]);
	}
	swap_ranges();
}

typedef enum {
	LINE_NONE,
	LINE_ACC_ADD,
	LINE_ADD_ACC,
	LINE_ACC_SUB,
	LINE_SUB_ACC,
} LineType;
typedef enum {
	CONDITION_NONE,
	CONDITION_LT,
	CONDITION_GT,
} ConditionType;

LineType get_line_type(char* line, result_t* out) {
	if (sscanf(line, "acc = acc - %lli", out) == 1) {
		return LINE_ACC_SUB;
	} else if (sscanf(line, "acc = %lli - acc", out) == 1) {
		return LINE_SUB_ACC;
	} else if (sscanf(line, "acc = acc + %lli", out) == 1) {
		return LINE_ACC_ADD;
	} else if (sscanf(line, "acc = %lli + acc", out) == 1) {
		return LINE_ADD_ACC;
	}

	printf("uninterpreted line: %s\n", line);
	return LINE_NONE;
}
ConditionType get_line_condition(char* line, result_t* out) {
	size_t line_len = strlen(line);
	size_t if_offset = 0;
	while (if_offset + 1 < line_len) {
		if (line[if_offset] == 'i' && line[if_offset + 1] == 'f')
			break;
		if_offset++;
	}

	if (sscanf(line + if_offset, "if acc < %lli", out) == 1) {
		return CONDITION_LT;
	} else if (sscanf(line + if_offset, "if acc > %lli", out) == 1) {
		return CONDITION_GT;
	}

	return CONDITION_NONE;
}

typedef struct {
	LineType line_type;
	result_t line_a;
	ConditionType condition_type;
	result_t condition_a;
} LineInfo;

result_t safe_sub(result_t a, result_t b);
result_t safe_add(result_t a, result_t b) {
	if (b < 0)
		return safe_sub(a, -b);

	if (INT64_MAX - b <= a)
		return INT64_MAX;

	return a + b;
}
result_t safe_sub(result_t a, result_t b) {
	if (b < 0)
		return safe_add(a, b > INT64_MIN ? -b : INT64_MAX);

	if (INT64_MIN + b >= a)
		return INT64_MIN;

	return a - b;
}

LineInfo line_info;

ValueRange get_line_range_forward(ValueRange after_in) {
	ValueRange before_out = after_in;
	switch (line_info.line_type) {
		case LINE_ACC_SUB:
			before_out.from = safe_sub(after_in.from, line_info.line_a);
			before_out.to = safe_sub(after_in.to, line_info.line_a);
			break;
		case LINE_SUB_ACC:
			before_out.from = safe_sub(line_info.line_a, after_in.from);
			before_out.to = safe_sub(line_info.line_a, after_in.to);
			break;
		case LINE_ACC_ADD:
			before_out.from = safe_add(after_in.from, line_info.line_a);
			before_out.to = safe_add(after_in.to, line_info.line_a);
			break;
		case LINE_ADD_ACC:
			before_out.from = safe_add(line_info.line_a, after_in.from);
			before_out.to = safe_add(line_info.line_a, after_in.to);
			break;
	}
	ValueRange_fix(&before_out);
	return before_out;
}
ValueRange process_range_forward(ValueRange accumulator_in) {
	switch (line_info.condition_type) {
		case CONDITION_LT:
			if (accumulator_in.from < line_info.condition_a) {
				ValueRange temp = accumulator_in;
				temp.to = min(accumulator_in.to, line_info.condition_a - 1);
				accumulator_in.from = line_info.condition_a;
				add_range(get_line_range_forward(temp));
			}
			add_range(accumulator_in);
			break;
		case CONDITION_GT:
			if (accumulator_in.to > line_info.condition_a) {
				ValueRange temp = accumulator_in;
				temp.from = max(accumulator_in.from, line_info.condition_a + 1);
				accumulator_in.to = line_info.condition_a;
				add_range(get_line_range_forward(temp));
			}
			add_range(accumulator_in);
			break;
		default:
			add_range(get_line_range_forward(accumulator_in));
			break;
	}
}

ValueRange get_line_range_reverse(ValueRange after_in) {
	ValueRange before_out = after_in;

	switch (line_info.line_type) {
		case LINE_ACC_SUB:
			before_out.from = safe_add(after_in.from, line_info.line_a);
			before_out.to = safe_add(after_in.to, line_info.line_a);
			break;
		case LINE_SUB_ACC:
			before_out.from = safe_sub(line_info.line_a, after_in.from);
			before_out.to = safe_sub(line_info.line_a, after_in.to);
			break;
		case LINE_ACC_ADD:
			before_out.from = safe_sub(after_in.from, line_info.line_a);
			before_out.to = safe_sub(after_in.to, line_info.line_a);
			break;
		case LINE_ADD_ACC:
			before_out.from = safe_sub(after_in.from, line_info.line_a);
			before_out.to = safe_sub(after_in.to, line_info.line_a);
			break;
	}

	ValueRange_fix(&before_out);
	return before_out;
}
ValueRange process_range_reverse(ValueRange accumulator_in) {
	ValueRange accumulator_out = get_line_range_reverse(accumulator_in);

	switch (line_info.condition_type) {
		case CONDITION_LT:
			if (accumulator_in.to >= line_info.condition_a) {
				ValueRange temp = accumulator_in;
				temp.from = max(line_info.condition_a, temp.from);
				add_range(temp);
			}
			if (accumulator_out.from < line_info.condition_a) {
				ValueRange temp = accumulator_out;
				temp.to = min(temp.to, line_info.condition_a - 1);
				add_range(temp);
			}
			break;
		case CONDITION_GT:
			if (accumulator_in.from <= line_info.condition_a) {
				ValueRange temp = accumulator_in;
				temp.to = min(line_info.condition_a, temp.to);
				add_range(temp);
			}
			if (accumulator_out.to > line_info.condition_a) {
				ValueRange temp = accumulator_out;
				temp.from = max(temp.from, line_info.condition_a + 1);
				add_range(temp);
			}
			break;
		default:
			add_range(accumulator_out);
			break;
	}
}

int main() {
	add_range(ValueRange_new(2026, 2026, 1));
	swap_ranges();

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");
		ASSERT(line_count < MAX_LINES_SIZE, "MAX_LINES_SIZE too small");
		ASSERT(strlen(fileReader.readBuffer) < MAX_LINES_LENGTH, "MAX_LINES_LENGTH too small");
		strcpy(lines[line_count++], fileReader.readBuffer);
	}

	for (int n = line_count - 1; n >= 0; n--) {
		char* line = (char*)lines[n];
		printf("%i | (%.2f%%) | %s:\n", value_count, (float)(line_count - n - 1) / (float)(line_count - 1) * 100.0f, line);

		line_info.line_type = get_line_type(line, &line_info.line_a);
		line_info.condition_type = get_line_condition(line, &line_info.condition_a);

		for (int i = 0; i < value_count; i++) {
			process_range_reverse(values[i]);
		}

		swap_ranges();
		merge_ranges();
	}

	result_t count = 0;
	for (int i = 0; i < value_count; i++) {
		count += values[i].to - values[i].from + 1;
	}
	printf("Total cost: %lli\n", count);
}