#include <common/common.h>

typedef struct {
	int key;
	int count;
} Data;

#define DATA_LENGTH 500

int main() {
	int key_count = 0;
	Data keys[DATA_LENGTH];

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		int key;
		sscanf(fileReader.readBuffer, "%i\n", &key);

		int existing_index = -1;
		for (int i = 0; i < key_count; i++) {
			if (keys[i].key != key)
				continue;
			existing_index = i;
			break;
		}

		if (existing_index == -1) {
			existing_index = key_count++;
			ASSERT(existing_index < DATA_LENGTH, "");

			keys[existing_index].key = key;
			keys[existing_index].count = 0;
		}

		keys[existing_index].count++;
	}

	Data temp;
	bool sorted = false;
	while (!sorted) {
		sorted = true;

		for (int i = 1; i < key_count; i++) {
			if (keys[i - 1].count <= keys[i].count)
				continue;

			temp = keys[i - 1];
			keys[i - 1] = keys[i];
			keys[i] = temp;

			sorted = false;
		}
	}

	printf("Worst 3 keys:\n");
	int total = 1;
	for (int i = 0; i < 3; i++) {
		total *= keys[i].key;
		printf("- %i\n", keys[i].key);
	}

	printf("Output: %i\n", total);
}