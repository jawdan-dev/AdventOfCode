#include <common/common.h>

static const char ORDER[6] = "roygbv";

int get_char_index(char c) {
	int index = 0;
	while (index < ARRAY_SIZE(ORDER) && ORDER[index] != c)
		index++;
	return index;
}

int main() {
	int total_travel_length = 0;

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		// math approach
		int counts[6] = { 0 };
		for (int i = 0; i < fileReader.readBufferLength; i++) {
			counts[get_char_index(fileReader.readBuffer[i])]++;
		}

		counts[0]++;
		for (int i = 0; i < ARRAY_SIZE(counts); i++) {
			if (counts[i] <= 0)
				continue;
			total_travel_length += (counts[i] - 1) * 6;
		}

		// NOTE: wondering if the following could be omitted into a += 5*6 tbh...
		// NOTE_2: this cant be omitted actually!! my input was missing the use of an entire character :)

		int last = 0;
		while (counts[last] <= 0)
			last++;

		for (int i = 1; i < ARRAY_SIZE(counts); i++) {
			if (counts[i] <= 0)
				continue;
			total_travel_length += 6 - (i - last);
			last = i;
		}
	}

	printf("Distance traveled: %i\n", total_travel_length);
}