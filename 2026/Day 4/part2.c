#include <common/common.h>

#define INSTRUCTION_TARGET_MAX 20000
char instruction_target[INSTRUCTION_TARGET_MAX];
int instruction_target_length = 0;

#define SEQUENCE_MAX INSTRUCTION_TARGET_MAX
char sequence[SEQUENCE_MAX];
int sequence_length = 0;

bool is_sequence_valid() {
	for (int i = 0; i < instruction_target_length; i++) {
		if (instruction_target[i] == sequence[i % sequence_length])
			continue;

		if (sequence[i % sequence_length] == '?') {
			sequence[i % sequence_length] = instruction_target[i];
			continue;
		}

		if (instruction_target[i] == '?')
			continue;

		return false;
	}

	return true;
}

int get_shortest_sequence_length() {
	char temp_sequence[SEQUENCE_MAX];

	while (sequence_length < instruction_target_length) {
		sequence[sequence_length] = '?';
		sequence_length++;

		int temp_sequence_length = sequence_length;
		memcpy(temp_sequence, sequence, sequence_length);

		if (is_sequence_valid())
			break;

		memcpy(sequence, temp_sequence, sequence_length);
		sequence_length = temp_sequence_length;
	}
	return sequence_length;
}

int main() {
	int instruction_count = 0;

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		ASSERT(instruction_target_length + fileReader.readBufferLength <= INSTRUCTION_TARGET_MAX, "INSTRUCTION_TARGET_MAX too small :)");
		memcpy(instruction_target + instruction_target_length, fileReader.readBuffer, fileReader.readBufferLength);
		instruction_target_length += fileReader.readBufferLength;
	}

	sequence_length = 0;
	instruction_count += get_shortest_sequence_length();

	for (int i = 0; i < instruction_target_length; i++)
		printf("%c", instruction_target[i]);
	printf(" : ");
	for (int i = 0; i < sequence_length; i++)
		printf("%c", sequence[i]);
	printf(" (%i)\n", sequence_length);

	printf("\nMinimum Instruction Count: %i\n", instruction_count);
}