#include <common/common.h>

////////////////////////////////////////////////////////////////////////////////

const char WALL = '#';

typedef int depth_t;
const depth_t expansion_count = 0;

typedef int64_t position_t;
typedef int64_t distance_t;

////////////////////////////////////////////////////////////////////////////////

typedef enum {
	Direction_North,
	Direction_East,
	Direction_South,
	Direction_West,
	Direction_COUNT,
} Direction;
Direction Direction_flip(Direction direction) {
	switch (direction) {
		case Direction_North: return Direction_South;
		case Direction_East: return Direction_West;
		case Direction_South: return Direction_North;
		case Direction_West: return Direction_East;
	}
	return Direction_North;
}

////////////////////////////////////////////////////////////////////////////////

#define MAX_ROOM_SIZE 19
typedef struct {
	char id;
	int w, h;
	char template[MAX_ROOM_SIZE][MAX_ROOM_SIZE];
	char room[MAX_ROOM_SIZE][MAX_ROOM_SIZE];
	distance_t direction_distances[Direction_COUNT][Direction_COUNT]; // in/out
} Room;

#define MAX_ROOMS 50
Room rooms[MAX_ROOMS];
int room_count = 0;

Room* Room_get(char label) {
	for (int i = 0; i < room_count; i++) {
		if (rooms[i].id == label)
			return &rooms[i];
	}
	return nullptr;
}
char Room_get_tile(Room* room, position_t x, position_t y) {
	if (0 > x || x >= room->w || 0 > y || y >= room->h)
		return WALL;
	return room->room[x][y];
}

////////////////////////////////////////////////////////////////////////////////

typedef struct {
	position_t in_x, in_y;
	position_t out_x, out_y;
} Path;

void Direction_get_entry_pos(Room* room, Direction direction, position_t* x, position_t* y) {
	switch (direction) {
		case Direction_North:
			*x = room->w / 2;
			*y = 0;
			break;
		case Direction_East:
			*x = room->w - 1;
			*y = room->h / 2;
			break;
		case Direction_South:
			*x = room->w / 2;
			*y = room->h - 1;
			break;
		case Direction_West:
			*x = 0;
			*y = room->h / 2;
			break;
	}
}
void Direction_get_exit_pos(Room* room, Direction direction, position_t* x, position_t* y) {
	return Direction_get_entry_pos(room, Direction_flip(direction), x, y);
}

Path Path_from_directions(Room* room, Direction a, Direction b) {
	Path path;
	Direction_get_entry_pos(room, a, &path.in_x, &path.in_y);
	Direction_get_entry_pos(room, b, &path.out_x, &path.out_y);
	return path;
}

distance_t Path_get_distance(position_t a_x, position_t a_y, position_t b_x, position_t b_y) {
	return abs(b_x - a_x) + (abs(b_y - a_y));
}
distance_t Path_get_heuristic(distance_t cost, distance_t distance) {
	return cost + distance;
}
distance_t Path_get_scale(position_t room_w, depth_t depth) {
	if (depth <= 0)
		return 1;
	return Path_get_scale(room_w, depth - 1) * room_w;
}

typedef struct {
	position_t x, y;
	Direction direction;
} Check;
static const Check checks[4] = {
	{ .x = 0, .y = -1, .direction = Direction_North },
	{ .x = 1, .y = 0, .direction = Direction_East },
	{ .x = 0, .y = 1, .direction = Direction_South },
	{ .x = -1, .y = 0, .direction = Direction_West },
};

////////////////////////////////////////////////////////////////////////////////

typedef struct {
	Room* room;
	depth_t depth;
	Direction in, out
} MemoizationKey;
typedef distance_t MemoizationResult;
#include <common/memoization.h>

////////////////////////////////////////////////////////////////////////////////

distance_t Room_get_shortest_path_length(Room* room, Path* path) {
	if (Room_get_tile(room, path->in_x, path->in_y) == WALL)
		return -1;

	typedef struct {
		position_t x, y;
	} PrevNode;

	typedef struct {
		position_t x, y;
		distance_t cost, distance;
	} Node;

	static Node* nodes = nullptr;
	static size_t node_count = 0, node_capacity = 0;
	node_count = 0;

	static PrevNode* prev_nodes = nullptr;
	static size_t prev_node_count = 0, prev_node_capacity = 0;
	prev_node_count = 0;

	expandMemory((void**)&nodes, 1, &node_capacity, sizeof(*nodes));
	nodes[node_count++] = (Node) {
		.x = path->in_x,
		.y = path->in_y,
		.cost = 0,
		.distance = Path_get_distance(path->in_x, path->in_y, path->out_x, path->out_y),
	};

	while (node_count > 0) {
		int best_node = 0;
		for (int i = 1; i < node_count; i++) {
			if (Path_get_heuristic(nodes[best_node].cost, nodes[best_node].distance) <=
				Path_get_heuristic(nodes[i].cost, nodes[i].distance))
				continue;
			best_node = i;
		}

		Node node = nodes[best_node];
		bool inserted = false;

		expandMemory((void**)&prev_nodes, prev_node_count + 1, &prev_node_capacity, sizeof(PrevNode));
		prev_nodes[prev_node_count].x = node.x;
		prev_nodes[prev_node_count].y = node.y;
		prev_node_count++;

		if (node.distance == 0) {
			return node.cost;
		}

		Node c;
		for (int check_index = 0; check_index < ARRAY_SIZE(checks); check_index++) {
			c.x = node.x + checks[check_index].x;
			c.y = node.y + checks[check_index].y;
			if (Room_get_tile(room, c.x, c.y) == WALL)
				continue;

			c.cost = node.cost + 1;
			c.distance = Path_get_distance(c.x, c.y, path->out_x, path->out_y);

			bool already_found = false;
			for (int i = 0; i < prev_node_count; i++) {
				if (prev_nodes[i].x != c.x || prev_nodes[i].y != c.y)
					continue;
				already_found = true;
				break;
			}
			if (already_found)
				continue;

			if (!inserted) {
				nodes[best_node] = c;
				inserted = true;
			} else {
				expandMemory((void**)&nodes, node_count + 1, &node_capacity, sizeof(Node));
				nodes[node_count++] = c;
			}
		}

		if (inserted)
			continue;
		node_count--;
		for (int i = best_node; i < node_count; i++)
			nodes[i] = nodes[i + 1];
	}

	return -1;
}

distance_t Room_get_in_out_distance(Room* room, depth_t depth, Direction in, Direction out) {
	if (depth <= 0) {
		return room->direction_distances[in][out];
	}

	MemoizationKey key = {
		.room = room,
		.depth = depth,
		.in = in,
		.out = out,
	};

	MemoizationResult result = -1;
	if (Memoization_getResult(&key, &result))
		return result;

	Path path = Path_from_directions(room, in, out);
	distance_t path_scale = Path_get_scale(room->w, depth);

	typedef struct {
		position_t x, y;
		Direction entry_direction;
	} PrevNode;

	typedef struct {
		position_t x, y;
		Direction entry_direction;
		distance_t cost, distance;
	} Node;

	Node* nodes = nullptr;
	size_t node_count = 0, node_capacity = 0;

	PrevNode* prev_nodes = nullptr;
	size_t prev_node_count = 0, prev_node_capacity = 0;

	expandMemory((void**)&nodes, 1, &node_capacity, sizeof(*nodes));
	nodes[node_count++] = (Node) {
		.x = path.in_x,
		.y = path.in_y,
		.entry_direction = in,
		.cost = 0,
		.distance = Path_get_distance(path.in_x, path.in_y, path.out_x, path.out_y) * path_scale,
	};

	distance_t best_cost = -1;
	while (node_count > 0) {
		int best_node = 0;
		for (int i = 1; i < node_count; i++) {
			if (Path_get_heuristic(nodes[best_node].cost, nodes[best_node].distance) <=
				Path_get_heuristic(nodes[i].cost, nodes[i].distance))
				continue;
			best_node = i;
		}

		Node node = nodes[best_node];
		Room* node_room = Room_get(room->template[node.x][node.y]);
		bool inserted = false;

		expandMemory((void**)&prev_nodes, prev_node_count + 1, &prev_node_capacity, sizeof(PrevNode));
		prev_nodes[prev_node_count].x = node.x;
		prev_nodes[prev_node_count].y = node.y;
		prev_node_count++;

		if (node.distance == 0) {
			best_cost = node.cost + 1 + Room_get_in_out_distance(node_room, depth - 1, node.entry_direction, out);
			break;
		}

		Node c;
		for (int check_index = 0; node_room != nullptr && check_index < ARRAY_SIZE(checks); check_index++) {
			c.x = node.x + checks[check_index].x;
			c.y = node.y + checks[check_index].y;
			if (0 > c.x || c.x >= room->w || 0 > c.y || c.y >= room->h)
				continue;

			if (node.entry_direction == checks[check_index].direction)
				continue;
			c.entry_direction = Direction_flip(checks[check_index].direction);

			distance_t room_dist = Room_get_in_out_distance(node_room, depth - 1, node.entry_direction, checks[check_index].direction);
			if (room_dist <= -1)
				continue;
			c.cost = node.cost + 1 + room_dist;
			c.distance = Path_get_distance(c.x, c.y, path.out_x, path.out_y) * path_scale;

			bool already_found = false;
			for (int i = 0; i < prev_node_count; i++) {
				if (prev_nodes[i].x != c.x || prev_nodes[i].y != c.y || prev_nodes[i].entry_direction != c.entry_direction)
					continue;
				already_found = true;
				break;
			}
			if (already_found)
				continue;

			if (!inserted) {
				nodes[best_node] = c;
				inserted = true;
			} else {
				expandMemory((void**)&nodes, node_count + 1, &node_capacity, sizeof(Node));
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

	if (best_cost >= 0)
		best_cost -= 1;

	result = best_cost;
	Memoization_add(&key, &result);
	return result;
}

int main() {
	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		Room room_data;
		if (sscanf(fileReader.readBuffer, "Room \"%c\":", &room_data.id) != 1) {
			continue;
		}

		FileReader_readUntilDelim(&fileReader, "\n");
		FileReader_readMap(&fileReader, (char*)room_data.template, MAX_ROOM_SIZE, MAX_ROOM_SIZE, &room_data.w, &room_data.h);
		FileReader_readMap(&fileReader, (char*)room_data.room, MAX_ROOM_SIZE, MAX_ROOM_SIZE, &room_data.w, &room_data.h);

		ASSERT(room_count < MAX_ROOMS, "MAX_ROOMS too small");
		rooms[room_count++] = room_data;
	}
	for (int i = 0; i < room_count; i++) {
		Room* room = &rooms[i];
		for (int j = 0; j < Direction_COUNT; j++) {
			for (int k = 0; k < Direction_COUNT; k++) {
				Path path = Path_from_directions(room, j, k);
				room->direction_distances[j][k] = Room_get_shortest_path_length(room, &path);
			}
		}
	}

	Room* base_room = Room_get('T');
	distance_t shortest = Room_get_in_out_distance(base_room, 9, Direction_West, Direction_East);

	if (shortest == -1) {
		printf("couldnt find solution...\n");
		return 1;
	}

	printf("Shortest path: %lli\n", shortest);
}