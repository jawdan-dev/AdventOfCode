#include <common/common.h>

#define MAX_MAP_SIZE 500
char map[MAX_MAP_SIZE][MAX_MAP_SIZE];
int map_width, map_height;

typedef enum {
	Direction_North,
	Direction_East,
	Direction_South,
	Direction_West,
} Direction;
const Direction flip_direction(Direction direction) {
	switch (direction) {
		case Direction_North: return Direction_South;
		case Direction_East: return Direction_West;
		case Direction_South: return Direction_North;
		case Direction_West: return Direction_East;
	}
	return Direction_North;
}

bool tile_has_connection_to(int x, int y, Direction direction) {
	if (x < 0 || y < 0 || x >= map_width || y >= map_height)
		return false;

	switch (map[x][y]) {
		case '|': return direction == Direction_North || direction == Direction_South;
		case '-': return direction == Direction_East || direction == Direction_West;
		case 'F': return direction == Direction_East || direction == Direction_South;
		case '7': return direction == Direction_West || direction == Direction_South;
		case 'L': return direction == Direction_East || direction == Direction_North;
		case 'J': return direction == Direction_West || direction == Direction_North;
	}
	return false;
}
bool tile_could_have_connection_to(int x, int y, Direction direction) {
	if (x < 0 || y < 0 || x >= map_width || y >= map_height)
		return false;
	switch (map[x][y]) {
		case '.': return true;
		case '#': return false;
	}
	return tile_has_connection_to(x, y, direction);
}

char get_tile(int flag) {
	switch (flag) {
		case 0b0: return '#';
		case 0b0101: return '|';
		case 0b1010: return '-';
		case 0b0011: return 'L';
		case 0b0110: return 'F';
		case 0b1100: return '7';
		case 0b1001: return 'J';
	}
	return '.';
}

int get_char_cost(char c) {
	switch (c) {
		case '|': return 2;
		case '-': return 3;
		case 'F': return 5;
		case '7': return 7;
		case 'L': return 11;
		case 'J': return 13;
	}
	return 0;
}
uint64_t get_print_cost(char c, int x, int y) {
	return get_char_cost(c) * (uint64_t)(1 + (x * 1000) + (y * 1));
}

int main() {
	FileReader fileReader = FileReader_getInput();
	FileReader_readMap(&fileReader, (char*)map, MAX_MAP_SIZE, MAX_MAP_SIZE, &map_width, &map_height);

	typedef struct {
		int x, y;
		Direction check_direction;
	} Check;
	Check checks[4] = {
		{ .x = 0, .y = -1, .check_direction = Direction_North },
		{ .x = 1, .y = 0, .check_direction = Direction_East },
		{ .x = 0, .y = 1, .check_direction = Direction_South },
		{ .x = -1, .y = 0, .check_direction = Direction_West },
	};

	bool changed = true;
	while (changed) {
		changed = false;

		for (int x = 0; x < map_width; x++) {
			for (int y = 0; y < map_height; y++) {
				if (map[x][y] != '.')
					continue;

				int connection_count = 0;
				int connection_flags = 0;

				int could_count = 0;
				int could_flags = 0;
				for (int check_index = 0; check_index < ARRAY_SIZE(checks); check_index++) {
					if (tile_has_connection_to(
							x + checks[check_index].x,
							y + checks[check_index].y,
							flip_direction(checks[check_index].check_direction)
						)) {
						connection_count++;
						connection_flags |= 0b1 << check_index;
					}
					if (tile_could_have_connection_to(
							x + checks[check_index].x,
							y + checks[check_index].y,
							flip_direction(checks[check_index].check_direction)
						)) {
						could_count++;
						could_flags |= 0b1 << check_index;
					}
				}

				if (connection_count != 2 && could_count == 2) {
					connection_count = could_count;
					connection_flags = could_flags;
				}
				if (connection_count != 2)
					continue;

				char new = get_tile(connection_flags);
				ASSERT(map[x][y] != new, "ruh roh");

				map[x][y] = new;
				changed = true;
			}
		}
	}

	uint64_t cost = 0;
	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			printf("%c", map[x][y]);
			cost += get_print_cost(map[x][y], x, y);
		}
		printf("\n");
	}

	printf("total cost: %llu\n", cost);
}