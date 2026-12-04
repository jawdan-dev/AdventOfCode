#include <common/common.h>

const char POSSIBLE_CHARS[6] = "roygbv";
#define POSSIBLE_CHARS_COUNT (ARRAY_SIZE(POSSIBLE_CHARS))

#define INSTRUCTION_TARGET_MAX 500
char instruction_target[INSTRUCTION_TARGET_MAX];
int instruction_target_length = 0;

#define SEQUENCE_MAX INSTRUCTION_TARGET_MAX
char sequence[SEQUENCE_MAX];
int sequence_length = 0;

char get_sequence_breaker() {
	if (sequence_length == 0)
		return instruction_target[0];

	for (int i = 0; i < instruction_target_length; i++) {
		if (instruction_target[i] == sequence[i % sequence_length])
			continue;

		if (instruction_target[i] == '?')
			continue;

		return instruction_target[sequence_length];
	}
	return '\0';
}

int get_shortest_sequence_length() {
	while (sequence_length < instruction_target_length) {
		char breaker = get_sequence_breaker();

		if (breaker == '\0')
			return sequence_length;

		sequence_length++;

		if (breaker == '?') {
			int best = instruction_target_length;

			int test_sequence_length = sequence_length;
			for (int i = 0; i < POSSIBLE_CHARS_COUNT; i++) {
				sequence_length = test_sequence_length;
				sequence[sequence_length - 1] = POSSIBLE_CHARS[i];

				int count = get_shortest_sequence_length();
				if (count > best)
					continue;

				best = count;
			}
			return best;
		}

		sequence[sequence_length - 1] = breaker;
	}

	return instruction_target_length;
}

int main() {
	int instruction_count = 0;

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		ASSERT(fileReader.readBufferLength <= INSTRUCTION_TARGET_MAX, "INSTRUCTION_TARGET_MAX too small :)");
		memcpy(instruction_target, fileReader.readBuffer, fileReader.readBufferLength);
		instruction_target_length = fileReader.readBufferLength;

		sequence_length = 0;
		instruction_count += get_shortest_sequence_length();

		for (int i = 0; i < instruction_target_length; i++)
			printf("%c", instruction_target[i]);
		printf(" : ");
		for (int i = 0; i < sequence_length; i++)
			printf("%c", sequence[i]);
		printf(" (%i)\n", sequence_length);
	}

	printf("\nMinimum Instruction Count: %i\n", instruction_count);
}