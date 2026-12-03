#include <common/common.h>

#define MAP_MAX_SIZE 500

int main() {
	int map_w = 0, map_h = 0;
	bool map[MAP_MAX_SIZE][MAP_MAX_SIZE];

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		for (int i = 0; i < fileReader.readBufferLength; i++)
			map[i][map_h] = fileReader.readBuffer[i] == '#';

		map_w = max(map_w, fileReader.readBufferLength);
		map_h++;
	}

	// Brute force.
	int square_count = 0;
	for (int x = 0; x < map_w; x++) {
		for (int y = 0; y < map_h; y++) {
			int max_square_size = min(map_w - x, map_h - y);
			for (int sq_size = 1; sq_size < max_square_size; sq_size++) {
				for (int rot = 0; rot < sq_size; rot++) {
					if (!map[x + rot][y] || !map[x + sq_size][y + rot] || !map[x][y + sq_size - rot] || !map[x + sq_size - rot][y + sq_size])
						continue;
					square_count++;
				}
			}
		}
	}

	printf("Square Count: %i\n", square_count);
}