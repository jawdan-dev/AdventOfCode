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

#define MAX_ROBOTS 12
#define MAX_SEARCH 300000

#define MAX_PATH 600
typedef struct {
	Direction directions[MAX_PATH];
	int length;
} Path;

Path get_robot_shelter_path(Pos robot) {
	static bool node_checked[MAX_MAP_SIZE][MAX_MAP_SIZE];
	memset(node_checked, 0, sizeof(node_checked));

	typedef struct {
		int x, y;
		int cost;
		Path path;
	} Node;

	Node* nodes = nullptr;
	size_t node_capacity = 0;
	int node_count = 0;
	expandMemory((void**)&nodes, 1, &node_capacity, sizeof(Node));

	nodes[node_count++] = (Node) { .x = robot.x, .y = robot.y, .cost = 0, .path = { .length = 0 } };
	node_checked[robot.x][robot.y] = true;

	while (node_count > 0) {
		Node node = nodes[0];
		--node_count;
		for (int i = 0; i < node_count; i++)
			nodes[i] = nodes[i + 1];

		ASSERT(node.path.length < MAX_PATH, "MAX_PATH too small");
		for (int i = 0; i < ARRAY_SIZE(checks); i++) {
			if (!can_move(node.x, node.y, checks[i].check_direction))
				continue;

			Node c = { .x = node.x + checks[i].x, .y = node.y + checks[i].y, .cost = node.cost + 1 };
			memcpy(c.path.directions, node.path.directions, sizeof(*node.path.directions) * node.path.length);
			c.path.length = node.path.length;
			c.path.directions[c.path.length++] = checks[i].check_direction;

			if (node_checked[c.x][c.y])
				continue;

			if (map[c.x][c.y] == 'S')
				return c.path;

			expandMemory((void**)&nodes, node_count + 1, &node_capacity, sizeof(Node));
			nodes[node_count++] = c;
			node_checked[c.x][c.y] = true;
		}
	}

	ASSERT(false, "HECK");

	return (Path) {
		.length = 0
	};
}

Pos get_robot_shelter_pos(Pos robot) {
	static bool node_checked[MAX_MAP_SIZE][MAX_MAP_SIZE];
	memset(node_checked, 0, sizeof(node_checked));

	typedef struct {
		int x, y;
		int cost;
	} Node;

	static Node* nodes = nullptr;
	if (nodes == nullptr)
		nodes = (Node*)malloc(MAX_SEARCH * sizeof(Node));
	int node_count = 0;

	nodes[node_count++] = (Node) { .x = robot.x, .y = robot.y, .cost = 0 };
	node_checked[robot.x][robot.y] = true;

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
				return (Pos) { c.x, c.y };

			nodes[node_count++] = c;
			node_checked[c.x][c.y] = true;
		}
	}

	return robot;
}

int get_distance(Pos a, Pos b) {
	return abs(b.x - a.x) + abs(b.y - a.y);
}
int get_total_distance(Pos* robots, Pos* robot_targets, int robot_count) {
	int total = 0;
	for (int i = 0; i < robot_count; i++) {
		total = max(total, get_distance(robots[i], robot_targets[i]));
	}
	return total;
}
int get_best_distance(Path* paths, int robot_count) {
	int total = 0;
	for (int i = 0; i < robot_count; i++) {
		total = max(total, paths[i].length);
	}
	return total;
}
int get_all_robots_satisfied(Pos* robots, Pos* robot_targets, int robot_count) {
	for (int i = 0; i < robot_count; i++) {
		if (robots[i].x == robot_targets[i].x && robots[i].y == robot_targets[i].y)
			continue;
		return false;
	}
	return true;
}

int get_heuristic(int cost, int distance) {
	return cost + distance;
	return distance;
	return cost;
}
bool compare_heuristic(int a_cost, int a_dist, int b_cost, int b_dist) {
	return get_heuristic(a_cost, a_dist) <= get_heuristic(b_cost, b_dist);
}

void path_push(Path* path, Direction direction) {
	ASSERT(path->length < MAX_PATH, "MAX_PATH too small");
	for (int i = path->length; i > 0; i--)
		path->directions[i] = path->directions[i - 1];
	path->length++;
	path->directions[0] = direction;
}
void path_pop(Path* path) {
	ASSERT(path->length > 0, "path_pop - path empty");
	path->length--;
	for (int i = 0; i < path->length; i++)
		path->directions[i] = path->directions[i + 1];
}
void path_move(Path* path, Direction direction) {
	if (path->length > 0 && path->directions[0] == direction)
		return path_pop(path);
	path_push(path, flip_direction(direction));
}

int get_robot_required_moves(Pos* robots, int robot_count) {
	typedef struct {
		Pos robots[MAX_ROBOTS];
		Path paths[MAX_ROBOTS];
		int cost, distance;
		Direction direction;
	} Node;
	typedef struct {
		Pos robots[MAX_ROBOTS];
		Path paths[MAX_ROBOTS];
		int cost, distance;
	} PrevNode;

	Pos robot_shelters[MAX_ROBOTS];
	for (int i = 0; i < robot_count; i++) {
		robot_shelters[i] = get_robot_shelter_pos(robots[i]);
	}

	Node* nodes = nullptr;
	size_t node_capacity = 0;
	int node_count = 0;
	expandMemory((void**)&nodes, 1, &node_capacity, sizeof(Node));
	PrevNode* prev_nodes = nullptr;
	size_t prev_node_capacity = 0;
	int prev_node_count = 0;

	const size_t ROBOTS_CMP_SIZE = sizeof(Pos) * robot_count;
	const size_t PATH_CMP_SIZE = sizeof(Path) * robot_count;

	memcpy(nodes[0].robots, robots, ROBOTS_CMP_SIZE);
	for (int i = 0; i < robot_count; i++)
		nodes[0].paths[i] = get_robot_shelter_path(nodes[0].robots[i]);
	nodes[0].cost = 0;
	nodes[0].distance = get_best_distance(nodes[0].paths, robot_count);
	nodes[0].direction = -1;
	// nodes[0].distance = get_total_distance(nodes[0].robots, robot_shelters, robot_count);

	node_count++;

	Node c;
	int lowest_cost = 0;
	while (node_count > 0) {
		int best_node = 0;
		for (int i = 1; i < node_count; i++) {
			if (compare_heuristic(
					nodes[best_node].cost,
					nodes[best_node].distance,
					nodes[i].cost,
					nodes[i].distance
				))
				continue;
			best_node = i;
		}

		Node node = nodes[best_node];
		bool inserted = false;

		static int debug_counter = 0;
		if (++debug_counter % 10937 == 0) {
			printf("i: %5i | best h: %i | cost: %i | dist: %i | nodes: %i | prev: %i      \r", best_node, get_heuristic(nodes[best_node].cost, nodes[best_node].distance), nodes[best_node].cost, nodes[best_node].distance, node_count, prev_node_count);
			debug_counter = 0;
		}

		expandMemory((void**)&prev_nodes, prev_node_count + 1, &prev_node_capacity, sizeof(PrevNode));
		memcpy(prev_nodes[prev_node_count].robots, node.robots, ROBOTS_CMP_SIZE);
		memcpy(prev_nodes[prev_node_count].paths, node.paths, PATH_CMP_SIZE);
		prev_nodes[prev_node_count].cost = node.cost;
		prev_nodes[prev_node_count].distance = node.distance;
		prev_node_count++;

		if (lowest_cost > 0 && node.cost >= lowest_cost) {
			node_count--;
			for (int i = best_node; i < node_count; i++)
				nodes[i] = nodes[i + 1];
			continue;
		}

		if (get_all_robots_satisfied(node.robots, robot_shelters, robot_count)) {
			lowest_cost = node.cost;
			printf("\nlowest cost found: %i\n", lowest_cost);
			break;

			node_count--;
			for (int i = best_node; i < node_count; i++)
				nodes[i] = nodes[i + 1];
			continue;
		}

		for (int check_index = 0; check_index < ARRAY_SIZE(checks); check_index++) {
			c.direction = checks[check_index].check_direction;
			if (flip_direction(c.direction) == node.direction)
				continue;

			bool moved = false;
			for (int i = 0; i < robot_count; i++) {
				c.robots[i] = node.robots[i];
				c.paths[i] = node.paths[i];
				if (!can_move(c.robots[i].x, c.robots[i].y, checks[check_index].check_direction))
					continue;
				c.robots[i].x += checks[check_index].x;
				c.robots[i].y += checks[check_index].y;
				path_move(&c.paths[i], checks[check_index].check_direction);
				moved = true;
			}
			if (!moved)
				continue;

			c.cost = node.cost + 1;
			c.distance = get_best_distance(c.paths, robot_count);
			// int h = get_heuristic(c.cost, c.distance);

			bool better_exists = false;
			for (int i = 0; i < node_count; i++) {
				if (c.distance != nodes[i].distance)
					continue;
				if (c.cost < nodes[i].cost)
					continue;
				if (memcmp(c.robots, nodes[i].robots, ROBOTS_CMP_SIZE) != 0)
					continue;
				bool same_paths = true;
				for (int j = 0; j < robot_count; j++) {
					if (c.paths[j].length == nodes[i].paths[j].length &&
						memcmp(c.paths[j].directions, nodes[i].paths[j].directions, sizeof(Direction) * c.paths[j].length) == 0)
						continue;
					same_paths = false;
					break;
				}
				if (!same_paths)
					continue;
				better_exists = true;
				break;
			}
			if (better_exists)
				continue;

			bool already_found = false;
			for (int i = 0; i < prev_node_count; i++) {
				if (c.distance != prev_nodes[i].distance)
					continue;
				if (c.cost < prev_nodes[i].cost)
					continue;
				if (memcmp(c.robots, prev_nodes[i].robots, ROBOTS_CMP_SIZE) != 0)
					continue;
				bool same_paths = true;
				for (int j = 0; j < robot_count; j++) {
					if (c.paths[j].length == prev_nodes[i].paths[j].length &&
						memcmp(c.paths[j].directions, prev_nodes[i].paths[j].directions, sizeof(Direction) * c.paths[j].length) == 0)
						continue;
					same_paths = false;
					break;
				}
				if (!same_paths)
					continue;
				already_found = true;
				break;
			}
			if (already_found)
				continue;

			expandMemory((void**)&nodes, node_count + 1, &node_capacity, sizeof(Node));
			if (!inserted) {
				nodes[best_node] = c;
				inserted = true;
			} else {
				nodes[node_count++] = c;
			}
		}

		if (inserted)
			continue;
		node_count--;
		for (int i = best_node; i < node_count; i++)
			nodes[i] = nodes[i + 1];
	}

	free(nodes);
	free(prev_nodes);

	return lowest_cost;
}

uint64_t get_map_solve_total() {
	Pos robots[MAX_ROBOTS];
	int robot_count = 0;

	uint64_t total = 0;
	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			if (map[x][y] != '@')
				continue;

			robots[robot_count++] = (Pos) {
				.x = x,
				.y = y,
			};
		}
	}

	printf("-----------------\n");
	total += (uint64_t)get_robot_required_moves(robots, robot_count);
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

	printf("\n\nTotal cost: %llu\n", total);
}