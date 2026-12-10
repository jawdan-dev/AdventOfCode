#include <common/common.h>

#define MAX_MAP_SIZE 500
char map[MAX_MAP_SIZE][MAX_MAP_SIZE];
int map_width = 0, map_height = 0;

typedef struct {
	int x, y;
} Pos;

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

typedef struct {
	int x, y;
	Direction check_direction;
} Check;
static const Check checks[4] = {
	{ .x = 0, .y = -1, .check_direction = Direction_North },
	{ .x = 1, .y = 0, .check_direction = Direction_East },
	{ .x = 0, .y = 1, .check_direction = Direction_South },
	{ .x = -1, .y = 0, .check_direction = Direction_West },
};

bool is_wall(int x, int y) {
	if (x < 0 || y < 0 || x >= map_width || y >= map_height)
		return true;
	return map[x][y] == '#';
}
bool can_move(int x, int y, Direction direction_to) {
	for (int i = 0; i < ARRAY_SIZE(checks); i++) {
		if (checks[i].check_direction == direction_to) {
			return !is_wall(x + checks[i].x, y + checks[i].y);
		}
	}
	return true;
}

int get_robot_required_moves(int x, int y) {
	static bool node_checked[MAX_MAP_SIZE][MAX_MAP_SIZE];
	memset(node_checked, 0, sizeof(node_checked));

#define MAX_SEARCH 500
	typedef struct {
		int x, y;
		int cost;
	} Node;

	Node nodes[MAX_SEARCH];
	int node_count = 0;

	nodes[node_count++] = (Node) { .x = x, .y = y, .cost = 0 };
	node_checked[x][y] = true;

	while (node_count > 0 && node_count < MAX_SEARCH) {
		Node node = nodes[0];
		--node_count;
		for (int i = 0; i < node_count; i++)
			nodes[i] = nodes[i + 1];

		for (int i = 0; i < ARRAY_SIZE(checks); i++) {
			if (!can_move(node.x, node.y, checks[i].check_direction))
				continue;

			Node c = { .x = node.x + checks[i].x, .y = node.y + checks[i].y, .cost = node.cost + 1 };
			if (node_checked[c.x][c.y])
				continue;

			if (map[c.x][c.y] == 'S')
				return c.cost;

			nodes[node_count++] = c;
			node_checked[c.x][c.y] = true;
		}
	}

	return 0;
}

uint64_t get_map_solve_total() {
	uint64_t total = 0;
	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			if (map[x][y] != '@')
				continue;

			total += (uint64_t)get_robot_required_moves(x, y);
		}
	}

	return total;
}

int main() {
	uint64_t total = 1;
	map_width = 0;
	map_height = 0;

	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");
		if (fileReader.readBufferLength <= 0) {
			total *= get_map_solve_total();
			map_width = 0;
			map_height = 0;
			continue;
		}
		map_width = strlen(fileReader.readBuffer);
		for (int i = 0; i < map_width; i++)
			map[i][map_height] = fileReader.readBuffer[i];
		map_height++;
	}
	total *= get_map_solve_total();

	printf("Total cost: %llu\n", total);
}