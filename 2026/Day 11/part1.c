#include <common/common.h>

typedef int64_t result_t;

void interpret_line(char* line, result_t* accumulator) {
	result_t a;

	size_t line_len = strlen(line);
	size_t if_offset = 0;
	while (if_offset + 1 < line_len) {
		if (line[if_offset] == 'i' && line[if_offset + 1] == 'f')
			break;
		if_offset++;
	}

	if (sscanf(line + if_offset, "if acc < %lli", &a) == 1) {
		if (!(*accumulator < a))
			return;
	} else if (sscanf(line + if_offset, "if acc > %lli", &a) == 1) {
		if (!(*accumulator > a))
			return;
	}

	printf("%50s || %lli => ", line, *accumulator);

	if (sscanf(line, "acc = acc - %lli", &a) == 1) {
		*accumulator -= a;
		printf("acc-n | ");
	} else if (sscanf(line, "acc = %lli - acc", &a) == 1) {
		*accumulator = a - *accumulator;
		printf("n-acc | ");
	} else if (sscanf(line, "acc = acc + %lli", &a) == 1) {
		*accumulator += a;
		printf("acc+n | ");
	} else if (sscanf(line, "acc = %lli + acc", &a) == 1) {
		*accumulator = a + *accumulator;
		printf("n+acc | ");
	} else {
		printf("uninterpreted line.\n");
		return;
	}
	printf("%lli\n", *accumulator);
}

int main() {
	result_t accumulator = 2026;

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");
		interpret_line(fileReader.readBuffer, &accumulator);
	}

	printf("Total cost: %llu\n", accumulator);
}