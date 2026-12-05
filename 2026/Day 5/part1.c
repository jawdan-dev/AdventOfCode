#include <common/common.h>

#define MAX_INSTRUCTION_COUNT  500
#define MAX_INSTRUCTION_LENGTH 50
char instructions[MAX_INSTRUCTION_COUNT][MAX_INSTRUCTION_LENGTH];
int instruction_count = 0;

bool is_delim(char c) {
	switch (c) {
		case '[':
		case ']':
		case ' ': return true;
	}
	return false;
}

#define MAX_OBTAINED_COUNT 2000
int obtained[MAX_OBTAINED_COUNT];
int obtained_count = 0;

bool is_already_obtained(int value) {
	for (int i = 0; i < obtained_count; i++) {
		if (obtained[i] == value) {
			return true;
		}
	}
	return false;
}
void mark_obtained(int value) {
	if (is_already_obtained(value))
		return;
	ASSERT(obtained_count < MAX_OBTAINED_COUNT, "MAX_OBTAINED_COUNT too small");
	obtained[obtained_count++] = value;
}

int perform_instruction(int value, char* instruction) {
	int a, b;

	if (sscanf(instruction, "%i->%i", &a, &b) == 2) {
		printf("%s: %i => ", instruction, value);
		if (a == 0 && value == 0) {
			value = b;
		} else {
			int count = 0;
			int inv = 0;
			while (value > 0) {
				int digit = value % 10;
				value /= 10;
				if (digit == a)
					digit = b;
				inv *= 10;
				inv += digit;
				count++;
			}
			value = 0;
			while (count--) {
				value *= 10;
				value += inv % 10;
				inv /= 10;
			}
		}
		printf("%i\n", value);
	} else if (sscanf(instruction, "*%i", &a) == 1) {
		printf("%s: %i => ", instruction, value);
		value *= a;
		printf("%i\n", value);
	} else if (sscanf(instruction, "/%i", &a) == 1) {
		printf("%s: %i => ", instruction, value);
		value /= a;
		printf("%i\n", value);
	} else if (sscanf(instruction, "%i", &a) == 1) {
		printf("%s: %i => ", instruction, value);
		value *= 10;
		value += a;
		printf("%i\n", value);
	} else if (strcmp(instruction, "oct") == 0) {
		printf("%s: %i => ", instruction, value);
		int count = 0;
		int oct = 0;
		while (value > 0) {
			oct *= 10;
			oct += value % 8;
			value /= 8;
			count++;
		}
		value = 0;
		while (count--) {
			value *= 10;
			value += oct % 10;
			oct /= 10;
		}
		printf("%i\n", value);
	} else if (strcmp(instruction, "bksp") == 0) {
		value /= 10;
	} else {
		ASSERT(false, "unimplemented instruction?");
	}

	return value;
}
void get_total(int value, int depth) {
	for (int i = 0; i < instruction_count; i++) {
		int next = perform_instruction(value, instructions[i]);
		mark_obtained(next);
		if (depth >= 3)
			continue;
		get_total(next, depth + 1);
	}
}

int main() {
	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		for (int i = 0; i < fileReader.readBufferLength; i++) {
			while (i < fileReader.readBufferLength && is_delim(fileReader.readBuffer[i]))
				i++;
			if (i >= fileReader.readBufferLength)
				continue;

			int instruction_len = 0;
			while (i < fileReader.readBufferLength && !is_delim(fileReader.readBuffer[i])) {
				instructions[instruction_count][instruction_len++] = fileReader.readBuffer[i];
				ASSERT(instruction_len < MAX_INSTRUCTION_LENGTH, "MAX_INSTRUCTION_LENGTH too small");
				i++;
			}

			ASSERT(instruction_count < MAX_INSTRUCTION_COUNT, "MAX_INSTRUCTION_COUNT too small");
			instructions[instruction_count][instruction_len] = '\0';
			if (instruction_len > 0)
				instruction_count++;
		}
	}

	printf("instructions:\n");
	for (int i = 0; i < instruction_count; i++) {
		printf("%s\n", instructions[i]);
	}
	printf("--\n");

	// Brute force, my beloved.
	get_total(0, 1);

	printf("obtained %i entries:\n", obtained_count);
	int total = 0;
	for (int i = 0; i < obtained_count; i++) {
		// printf("%i\n", obtained[i]);
		total += obtained[i];
	}

	printf("Total: %i\n", total);
}