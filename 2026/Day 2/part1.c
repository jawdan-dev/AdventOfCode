#include <common/common.h>

static const char ORDER[6] = "roygbv";

int get_char_index(char c) {
	int index = 0;
	while (index < ARRAY_SIZE(ORDER) && ORDER[index] != c)
		index++;
	return index;
}

int get_distance_to_next(char current, char next) {
	static const char ORDER[6] = "roygbv";

	int current_index = get_char_index(current);
	int next_index = get_char_index(next);

	if (current_index == next_index) {
		return ARRAY_SIZE(ORDER);
	}

	if (next_index <= current_index) {
		return (ARRAY_SIZE(ORDER) - current_index) + next_index;
	}

	return next_index - current_index;
}

int main() {
	int total_travel_length = 0;

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		char current = 'r';
		for (int i = 0; i < fileReader.readBufferLength; i++) {
			char next = fileReader.readBuffer[i];
			total_travel_length += get_distance_to_next(current, next);
			current = next;
		}
	}

	printf("Distance traveled: %i\n", total_travel_length);
}