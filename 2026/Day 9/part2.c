#include <common/common.h>

#define MAX_MAP_SIZE 500
char map[MAX_MAP_SIZE][MAX_MAP_SIZE];
int map_width, map_height;

typedef struct {
	int x, y;
} Pos;

typedef struct {
	int min_x, min_y, min_w, min_h;
} Region;

char possible_traces[] = {
	'|',
	'-',
	'F',
	'7',
	'L',
	'J',
};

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

bool is_trace(char c) {
	switch (c) {
		case '|':
		case '-':
		case 'F':
		case '7':
		case 'L':
		case 'J': return true;
	}
	return false;
}
bool trace_has_connection_to(char c, Direction direction) {
	switch (c) {
		case '|': return direction == Direction_North || direction == Direction_South;
		case '-': return direction == Direction_East || direction == Direction_West;
		case 'F': return direction == Direction_East || direction == Direction_South;
		case '7': return direction == Direction_West || direction == Direction_South;
		case 'L': return direction == Direction_East || direction == Direction_North;
		case 'J': return direction == Direction_West || direction == Direction_North;
	}
	return false;
}
bool tile_has_connection_to(int x, int y, Direction direction) {
	if (x < 0 || y < 0 || x >= map_width || y >= map_height)
		return false;
	return trace_has_connection_to(map[x][y], direction);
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

Direction get_start_direction(char c) {
	switch (c) {
		case '|': return Direction_North;
		case '-': return Direction_East;
		case 'F': return Direction_East;
		case '7': return Direction_West;
		case 'L': return Direction_East;
		case 'J': return Direction_West;
	}
	return Direction_North;
}
Direction get_next_direction(char c, Direction in_direction) {
	Direction direction = flip_direction(in_direction);
	switch (c) {
		case '|': return direction != Direction_North ? Direction_North : Direction_South;
		case '-': return direction != Direction_East ? Direction_East : Direction_West;
		case 'F': return direction != Direction_East ? Direction_East : Direction_South;
		case '7': return direction != Direction_West ? Direction_West : Direction_South;
		case 'L': return direction != Direction_East ? Direction_East : Direction_North;
		case 'J': return direction != Direction_West ? Direction_West : Direction_North;
	}
	return Direction_North;
}
int get_direction_cx(Direction direction) {
	switch (direction) {
		case Direction_East: return 1;
		case Direction_West: return -1;
	}
	return 0;
}
int get_direction_cy(Direction direction) {
	switch (direction) {
		case Direction_South: return 1;
		case Direction_North: return -1;
	}
	return 0;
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
uint64_t get_map_cost() {
	uint64_t cost = 0;
	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			cost += get_print_cost(map[x][y], x, y);
		}
	}
	return cost;
}

bool place_satisfied() {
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

	bool changed_at_some_point = false;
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

		if (changed)
			changed_at_some_point = true;
	}
	return changed_at_some_point;
}

bool has_unsatisfied_loop() {
	static bool loop_checked[MAX_MAP_SIZE][MAX_MAP_SIZE];
	memset(loop_checked, 0, sizeof(loop_checked));

	int loop_count = 0;
	bool has_loose = false;
	bool has_unsolved = false;

	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			int cx = x, cy = y;
			if (map[cx][cy] == '.')
				has_unsolved = true;

			if (!is_trace(map[cx][cy]))
				continue;

			Direction cd = get_start_direction(map[cx][cy]);
			while (map[cx][cy] != '.' && !loop_checked[cx][cy]) {
				loop_checked[cx][cy] = true;

				cx += get_direction_cx(cd);
				cy += get_direction_cy(cd);
				cd = get_next_direction(map[cx][cy], cd);

				if (loop_checked[cx][cy]) {
					loop_count++;
				}
			}

			if (!loop_checked[cx][cy]) {
				cx = x, cy = y;
				cd = get_next_direction(map[cx][cy], flip_direction(get_start_direction(map[cx][cy])));
				cx += get_direction_cx(cd);
				cy += get_direction_cy(cd);
				cd = get_next_direction(map[cx][cy], cd);
				while (map[cx][cy] != '.' && !loop_checked[cx][cy]) {
					loop_checked[cx][cy] = true;

					cx += get_direction_cx(cd);
					cy += get_direction_cy(cd);
					cd = get_next_direction(map[cx][cy], cd);

					if (loop_checked[cx][cy]) {
						loop_count++;
					}
				}
			}

			if (map[cx][cy] == '.') {
				has_loose = true;
			}

			// Early exits.
			if (loop_count > 1)
				return true;
			if (loop_count > 0 && (has_loose || has_unsolved))
				return true;
		}
	}

	if (loop_count > 1)
		return true;
	if (loop_count == 0 && !has_unsolved)
		return true;
	if (loop_count > 0 && (has_loose || has_unsolved))
		return true;
	return false;
}

void solve_possible(int depth);

bool can_place_tile(char c, int x, int y, int remaining_depth) {
	if (remaining_depth < 0)
		return false;

#define MAX_DEPTH 21
	ASSERT(remaining_depth < MAX_DEPTH, "can_place_tile MAX_DEPTH too small");
	static char temp_map[MAX_DEPTH][MAX_MAP_SIZE][MAX_MAP_SIZE];
	memcpy(temp_map[remaining_depth], map, sizeof(map));

	map[x][y] = c;
	place_satisfied();

	bool result = true;
	if (result && has_unsatisfied_loop()) {
		result = false;
	}

	if (result && remaining_depth > 0) {
		solve_possible(remaining_depth - 1);
		if (has_unsatisfied_loop())
			result = false;
	}

	memcpy(map, temp_map[remaining_depth], sizeof(map));
	return result;
}

void solve_possible(int depth) {
	bool changed = true;
	while (changed) {
		changed = false;

		for (int x = 0; x < map_width; x++) {
			for (int y = 0; y < map_height; y++) {
				if (map[x][y] != '.')
					continue;

				char possible_last;
				int possible_count = 0;
				for (int i = 0; i < ARRAY_SIZE(possible_traces); i++) {
					if (!can_place_tile(possible_traces[i], x, y, depth))
						continue;

					possible_last = possible_traces[i];
					possible_count++;
				}

				if (possible_count != 1)
					continue;

				map[x][y] = possible_last;
				changed = true;
			}
		}

		if (place_satisfied()) {
			changed = true;
		}
	}
}

bool has_unsolved() {
	for (int x = 0; x < map_width; x++) {
		for (int y = 0; y < map_height; y++) {
			if (map[x][y] != '.')
				continue;
			return true;
		}
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////////
// micro loop

bool micro_place_satisfied(Pos* nodes, int node_count) {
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

	bool changed_at_some_point = false;
	bool changed = true;
	while (changed) {
		changed = false;

		for (int n = 0; n < node_count; n++) {
			int x = nodes[n].x;
			int y = nodes[n].y;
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

		if (changed)
			changed_at_some_point = true;
	}
	return changed_at_some_point;
}

bool micro_has_unsolved(Pos* nodes, int node_count) {
	for (int n = 0; n < node_count; n++) {
		int x = nodes[n].x;
		int y = nodes[n].y;
		if (map[x][y] != '.')
			continue;
		return true;
	}
	return false;
}

int micro_get_possibility_count(Pos* nodes, int node_count) {
	// int start_index = start / ARRAY_SIZE(possible_traces);
	// int start_possibility = start % ARRAY_SIZE(possible_traces);

	// for (int n = start_index; n < node_count; n++) {
	// int x = nodes[n].x;
	// int y = nodes[n].y;
	// }
}

bool micro_checked[MAX_MAP_SIZE][MAX_MAP_SIZE];
void solve_micro_loop(int x, int y) {
#define MAX_MICRO 200
	Pos nodes[MAX_MICRO];
	int node_count = 0;

	static const Pos checks[4] = {
		{ .x = 0, .y = -1 },
		{ .x = 1, .y = 0 },
		{ .x = 0, .y = 1 },
		{ .x = -1, .y = 0 },
	};

	int min_x = x, min_y = y;
	int max_x = x, max_y = y;

	nodes[node_count++] = (Pos) { .x = x, .y = y };
	micro_checked[x][y] = true;

	int check_index = 0;
	while (check_index < node_count) {
		Pos p = nodes[check_index++];

		min_x = min(min_x, p.x);
		min_y = min(min_y, p.y);
		max_x = max(max_x, p.x);
		max_y = max(max_y, p.y);

		for (int i = 0; i < ARRAY_SIZE(checks); i++) {
			Pos c = { .x = p.x + checks[i].x, .y = p.y + checks[i].y };
			if (c.x < 0 || c.y < 0 || c.x >= map_width || c.y >= map_height)
				continue;
			if (micro_checked[c.x][c.y])
				continue;
			if (map[c.x][c.y] != '.')
				continue;
			nodes[node_count++] = c;
			micro_checked[c.x][c.y] = true;
		}
	}

	printf("found micro of %i size @ %i,%i\n", check_index, x, y);

	micro_place_satisfied(nodes, node_count);
}

void get_micro_loop(int x, int y, Pos* nodes, int* node_count) {
#define MAX_MICRO 200
	*node_count = 0;

	static const Pos checks[4] = {
		{ .x = 0, .y = -1 },
		{ .x = 1, .y = 0 },
		{ .x = 0, .y = 1 },
		{ .x = -1, .y = 0 },
	};

	nodes[(*node_count)++] = (Pos) { .x = x, .y = y };
	micro_checked[x][y] = true;

	int check_index = 0;
	while (check_index < *node_count) {
		Pos p = nodes[check_index++];

		for (int i = 0; i < ARRAY_SIZE(checks); i++) {
			Pos c = { .x = p.x + checks[i].x, .y = p.y + checks[i].y };
			if (c.x < 0 || c.y < 0 || c.x >= map_width || c.y >= map_height)
				continue;
			if (micro_checked[c.x][c.y])
				continue;
			if (map[c.x][c.y] != '.')
				continue;
			nodes[(*node_count)++] = c;
			micro_checked[c.x][c.y] = true;
		}
	}
}

void solve_micro_loops() {
	memset(micro_checked, 0, sizeof(micro_checked));
	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			if (map[x][y] != '.')
				continue;
			if (micro_checked[x][y])
				continue;
			solve_micro_loop(x, y);
			return;
		}
	}
}

// micro loop
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
// recursive backtrack

char get_forced_connection(int x, int y) {
	if (map[x][y] != '.')
		return map[x][y];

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
		return '.';

	char new = get_tile(connection_flags);
	return new;
}

int backtrack_call_count = 0;
bool backtrack_checked[MAX_MAP_SIZE][MAX_MAP_SIZE] = {};
bool backtrack_solve(int x, int y, Direction direction) {
	backtrack_call_count++;
	if (backtrack_checked[x][y]) {
		if (has_unsatisfied_loop())
			return false;
		printf("backtrack to %i,%i\n", x, y);
		return true;
	}
	backtrack_checked[x][y] = true;

	char c = map[x][y];
	if (is_trace(c)) {
		direction = get_next_direction(c, direction);
		if (backtrack_solve(
				x + get_direction_cx(direction),
				y + get_direction_cy(direction),
				direction
			))
			return true;
		backtrack_checked[x][y] = false;
		return false;
	}

	char forced = get_forced_connection(x, y);
	if (forced != '.') {
		Direction next_direction = get_next_direction(forced, direction);
		int next_x = x + get_direction_cx(next_direction);
		int next_y = y + get_direction_cy(next_direction);
		map[x][y] = forced;
		if (backtrack_solve(next_x, next_y, next_direction))
			return true;
	} else {
		for (int i = 0; i < ARRAY_SIZE(possible_traces); i++) {
			char p = possible_traces[i];

			if (!trace_has_connection_to(p, flip_direction(direction)))
				continue;

			Direction next_direction = get_next_direction(p, direction);
			int next_x = x + get_direction_cx(next_direction);
			int next_y = y + get_direction_cy(next_direction);
			if (!tile_could_have_connection_to(next_x, next_y, flip_direction(next_direction)))
				continue;

			map[x][y] = p;
			if (backtrack_solve(next_x, next_y, next_direction))
				return true;
		}
	}

	map[x][y] = c;
	backtrack_checked[x][y] = false;

	return false;
}

// recursive backtrack
////////////////////////////////////////////////////////////////////////////////
// microloops & backtracking

void clear_microloop(const Pos* nodes, int node_count) {
	for (int i = 0; i < node_count; i++) {
		map[nodes[i].x][nodes[i].y] = '.';
	}
}

void print_microloop(const Pos* nodes, int node_count) {
	if (node_count <= 0)
		return;

	int min_x = nodes[0].x, min_y = nodes[0].y;
	int max_x = nodes[0].x, max_y = nodes[0].y;

	for (int i = 1; i < node_count; i++) {
		min_x = min(min_x, nodes[i].x);
		min_y = min(min_y, nodes[i].y);
		max_x = max(max_x, nodes[i].x);
		max_y = max(max_y, nodes[i].y);
	}

	for (int y = max(0, min_y - 1); y < min(map_height, max_y + 2); y++) {
		for (int x = max(0, min_x - 1); x < min(map_width, max_x + 2); x++) {
			if (min_x <= x && x <= max_x && min_y <= y && y <= max_y) {
				printf("\x1b[0;0m");
			} else {
				printf("\x1b[1;31m");
			}
			printf("%c", map[x][y]);
		}
		printf("\x1b[0;0m\n");
	}
}

bool microloop_has_unsolved(const Pos* nodes, int node_count) {
	for (int i = 0; i < node_count; i++) {
		if (map[nodes[i].x][nodes[i].y] == '.')
			return true;
	}
	return false;
}

int get_microloop_possible_configurations(const Pos* nodes, int node_count, int* solution_index, int depth) {
	if (node_count <= 0) {
		if (has_unsatisfied_loop() || microloop_has_unsolved(nodes - depth, depth)) {
			return 0;
		}

		if (solution_index != nullptr) {
			if (*solution_index <= 0)
				return -1;
			(*solution_index)--;
		}

		return 1;
	}

	int total = 0;
	const Pos* const node = &nodes[0];
	nodes++;
	node_count--;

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

	char forced = get_forced_connection(node->x, node->y);
	if (forced != '.') {
		map[node->x][node->y] = forced;

		int result = get_microloop_possible_configurations(nodes, node_count, solution_index, depth + 1);
		if (result == -1)
			return result;
		total += result;
	} else {
		for (int i = 0; i < ARRAY_SIZE(possible_traces); i++) {
			char p = possible_traces[i];

			bool can_place = true;
			for (int check_index = 0; check_index < ARRAY_SIZE(checks); check_index++) {
				if (!trace_has_connection_to(p, checks[check_index].check_direction)) {
					if (!tile_has_connection_to(
							node->x + checks[check_index].x,
							node->y + checks[check_index].y,
							flip_direction(checks[check_index].check_direction)
						)) {
						continue;
					}
				} else if (tile_could_have_connection_to(
							   node->x + checks[check_index].x,
							   node->y + checks[check_index].y,
							   flip_direction(checks[check_index].check_direction)
						   )) {
					continue;
				}

				can_place = false;
				break;
			}
			if (!can_place)
				continue;

			map[node->x][node->y] = p;
			int result = get_microloop_possible_configurations(nodes, node_count, solution_index, depth + 1);
			if (result == -1)
				return result;
			total += result;
		}
	}

	map[node->x][node->y] = '.';
	return total;
}

void solve_simple_micro_loops() {
	Pos nodes[MAX_MICRO];
	int node_count = 0;

	bool changed = true;
	while (changed) {
		changed = false;
		for (int y = 0; y < map_height; y++) {
			for (int x = 0; x < map_width; x++) {
				if (map[x][y] != '.')
					continue;

				get_micro_loop(x, y, nodes, &node_count);
				int possible_loop_count = get_microloop_possible_configurations(nodes, node_count, nullptr, 0);
				ASSERT(possible_loop_count > 0, "COOKED.");
				if (possible_loop_count == 1) {
					int solution_index = 0;
					printf("Solving microloop %i,%i\r", x, y);
					get_microloop_possible_configurations(nodes, node_count, &solution_index, 0);
					changed = true;
				}
			}
		}
	}
	printf("\n");
}
bool solve_all_micro_loops_recursive() {
	static int trial_counter = 0;
	trial_counter++;

	Pos nodes[MAX_MICRO];
	int node_count = 0;
	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			if (map[x][y] != '.')
				continue;

			get_micro_loop(x, y, nodes, &node_count);
			int possible_loop_count = get_microloop_possible_configurations(nodes, node_count, nullptr, 0);
			if (possible_loop_count <= 0)
				return false;

			// printf("handling complex microloop @ %5i,%5i\r", x, y);
			for (int i = 0; i < possible_loop_count; i++) {
				int solution_index = i;
				get_microloop_possible_configurations(nodes, node_count, &solution_index, 0);

				if (solve_all_micro_loops_recursive())
					return true;

				clear_microloop(nodes, node_count);
			}

			return false;
		}
	}

	printf("trial counter: %i\r", trial_counter);

	if (has_unsatisfied_loop())
		return false;
	if (has_unsolved())
		return false;

	printf("\n");
	return true;
}

////////////////////////////////////////////////////////////////////////////////

int main() {
	FileReader fileReader = FileReader_getInput();
	FileReader_readMap(&fileReader, (char*)map, MAX_MAP_SIZE, MAX_MAP_SIZE, &map_width, &map_height);

	int state[MAX_MAP_SIZE][MAX_MAP_SIZE] = { 0 };
#define MARK(val)                                       \
	for (int y = 0; y < map_height; y++) {              \
		for (int x = 0; x < map_width; x++) {           \
			if (state[x][y] == 0 && map[x][y] != '.') { \
				state[x][y] = val;                      \
			}                                           \
		}                                               \
	}

	place_satisfied();
	MARK(1);
	solve_simple_micro_loops();
	MARK(2);
	solve_all_micro_loops_recursive();
	MARK(3);

	// place_satisfied();
	// place_satisfied();

	int highlight_state_last = 0;
	for (int y = 0; y < map_height; y++) {
		for (int x = 0; x < map_width; x++) {
			int highlight_state = state[x][y];
			if (map[x][y] == '.')
				highlight_state = -1;

			if (highlight_state_last != highlight_state) {
				highlight_state_last = highlight_state;
				switch (highlight_state_last) {
					default: printf("\x1b[0;0m"); break;
					case -1: printf("\x1b[1;31m"); break;
					case 2: printf("\x1b[1;32m"); break;
					case 3: printf("\x1b[1;33m"); break;
				}
			}
			printf("%c", map[x][y]);
		}
		printf("\n");
	}
	printf("total cost: %llu\n", get_map_cost());

	if (has_unsolved()) {
		printf("\x1b[1;31mthere are still some unsolved....\x1b[0;0m\n");
	}
}