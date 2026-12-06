#include <common/common.h>

#define MAX_NODE_CAPACITY	 2500
#define MAX_NODE_CONNECTIONS 50

int node_connections[MAX_NODE_CAPACITY][MAX_NODE_CONNECTIONS];
int node_connection_count[MAX_NODE_CAPACITY] = { 0 };
int node_count_max = 0;

#define SEEN_MAX MAX_NODE_CAPACITY
int seen[SEEN_MAX];

struct {
	int x, y;
	int root;
} node_positions[MAX_NODE_CAPACITY];

int get_first_common_connection(int a, int b, int ignore_node) {
	for (int i = 0; i < node_connection_count[a]; i++) {
		for (int j = 0; j < node_connection_count[b]; j++) {
			if (node_connections[a][i] != node_connections[b][j])
				continue;
			int common = node_connections[a][i];
			if (common == ignore_node)
				continue;
			return common;
		}
	}
	return -1;
}

bool is_root(int node) {
	return node_positions[node].root == node;
}
bool has_root(int node) {
	return node_positions[node].root != -1;
}

int set_root(int node, int x, int y) {
	node_positions[node].root = node;
	node_positions[node].x = x;
	node_positions[node].y = y;
}
void rotate_non_rooted(int root) {
	printf("# rotate_non_rooted(%i)\n", root);
	for (int i = 0; i <= node_count_max; i++) {
		if (is_root(i) || !has_root(i))
			continue;

		int cx = node_positions[i].x - node_positions[root].x;
		int cy = node_positions[i].y - node_positions[root].y;

		int rx = cy;
		int ry = -cx;

		node_positions[i].x = node_positions[root].x + rx;
		node_positions[i].y = node_positions[root].y + ry;
	}
}
void invert_non_rooted(int root) {
	printf("# invert_non_rooted(%i)\n", root);
	for (int i = 0; i <= node_count_max; i++) {
		if (is_root(i) || !has_root(i))
			continue;

		int cx = node_positions[i].x - node_positions[root].x;
		int cy = node_positions[i].y - node_positions[root].y;

		int rx = cy;
		int ry = cx;

		node_positions[i].x = node_positions[root].x + rx;
		node_positions[i].y = node_positions[root].y + ry;
	}
}

bool has_common_connection(int a, int b) {
	for (int i = 0; i < node_connection_count[a]; i++) {
		for (int j = 0; j < node_connection_count[b]; j++) {
			if (node_connections[a][i] != node_connections[b][j])
				continue;
			return true;
		}
	}
	return false;
}

bool already_rotated = false;
bool already_inverted = false;
void try_place_node(int node, int x, int y, int root) {
	if (is_root(node)) {
		int root_x = node_positions[node].x;
		int root_y = node_positions[node].y;

		node_positions[node].root = root;
		node_positions[node].x = x;
		node_positions[node].y = y;

		// REORIENTATE!!!
		if (node_positions[node].x != root_x || node_positions[node].y != root_y) {
			ASSERT(!already_rotated || !already_inverted, "Roots aint rooting");

			if (already_rotated && !already_inverted) {
				invert_non_rooted(root);
			}

			bool rotated_all_nice = true;
			for (int i = 0; i < 4; i++) {
				if (node_positions[node].x != root_x || node_positions[node].y != root_y) {
					rotate_non_rooted(root);
					rotated_all_nice = false;
					continue;
				}
				rotated_all_nice = true;
				break;
			}
			already_rotated = true;
			if (!rotated_all_nice) {
				return try_place_node(node, root_x, root_y, root);
			}
		}

		x = node_positions[node].x;
		y = node_positions[node].y;
	}

	node_positions[node].root = root;
	node_positions[node].x = x;
	node_positions[node].y = y;

	// printf("+ placed %i @ %i,%i\n", node, node_positions[node].x, node_positions[node].y);
}

struct Pos {
	int x, y;
};
int try_unfold_node(int node) {
	// printf("unfolding node %i\n", node);
	ASSERT(has_root(node), "try_unfold_node on unrooted?");

	for (int i = 0; i < node_connection_count[node]; i++) {
		int a = node_connections[node][i];
		for (int j = i + 1; j < node_connection_count[node]; j++) {
			int b = node_connections[node][j];

			if (!has_root(a) || !has_root(b))
				continue;

			int common = get_first_common_connection(a, b, node);
			if (common == -1) {
				continue;
			}
			if (has_root(common) && node_positions[common].root == node_positions[node].root)
				continue;

			int cx = node_positions[b].x - node_positions[a].x;
			int cy = node_positions[b].y - node_positions[a].y;

			int rx = cx;
			int ry = 0;

			if (node_positions[node].x == node_positions[a].x + rx &&
				node_positions[node].y == node_positions[a].y + ry) {
				rx = 0;
				ry = cy;
			}

			try_place_node(common, node_positions[a].x + rx, node_positions[a].y + ry, node_positions[node].root);
			return common;
		}
	}

	int placed_count = 0;
	int last_unplaced = -1;
	int xo = 0, yo = 0;
	for (int i = 0; i < node_connection_count[node]; i++) {
		int a = node_connections[node][i];
		if (has_root(a)) {
			placed_count++;
			xo += node_positions[a].x - node_positions[node].x;
			yo += node_positions[a].y - node_positions[node].y;
			continue;
		}
		last_unplaced = a;
	}

	if (node_connection_count[node] == 4 && placed_count == 3) {
		ASSERT(last_unplaced != -1, "last_unplaced has hecked up what");
		try_place_node(last_unplaced, node_positions[node].x - xo, node_positions[node].y - yo, node_positions[node].root);
		return last_unplaced;
	}

	return -1;
}
void unfold_root(int root) {
	ASSERT(is_root(root), "unfold_root given a non-root");
	printf("- rooted by %i @ %i,%i\n", root, node_positions[root].x, node_positions[root].y);

	int march_count = 0;
	struct Pos march_pos[4] = {
		{ .x = +0, .y = +1 },
		{ .x = +1, .y = +0 },
		{ .x = +0, .y = -1 },
		{ .x = -1, .y = +0 },
	};

	int last_node = -1;
	for (int i = 0; i < node_connection_count[root]; i++) {
		int node = node_connections[root][i];
		node_positions[node].root = root;

		if (last_node != -1 && get_first_common_connection(last_node, node, root) == -1 && march_count + 1 < ARRAY_SIZE(march_pos)) {
			struct Pos temp = march_pos[march_count];
			march_pos[march_count] = march_pos[march_count + 1];
			march_pos[march_count + 1] = temp;
		}
		last_node = node;

		node_positions[node].x = node_positions[root].x + march_pos[march_count].x;
		node_positions[node].y = node_positions[root].y + march_pos[march_count].y;
		march_count++;

		printf("- placed %i @ %i,%i\n", node, node_positions[node].x, node_positions[node].y);
	}
}

void unfold_positions() {
	int placed[MAX_NODE_CAPACITY];
	int placed_count = 0;

	for (int i = 0; i <= node_count_max; i++) {
		if (!is_root(i))
			continue;

		unfold_root(i);

		// Mark as placed :)
		placed[placed_count++] = i;
		for (int j = 0; j < node_count_max; j++) {
			if (node_positions[j].root != i)
				continue;
			placed[placed_count++] = j;
		}
		break;
	}

	bool unfolded = true;
	while (unfolded) {
		unfolded = false;
		for (int i = 0; i < placed_count; i++) {
			int unfold = try_unfold_node(placed[i]);
			if (unfold == -1)
				continue;

			placed[placed_count++] = unfold;
			unfolded = true;
		}
	}
}

void print_node(int node) {
	printf("node %i @ (%i,%i) | root: %i\n", node, node_positions[node].x, node_positions[node].y, node_positions[node].root);
}

int main() {
	FileReader fileReader = FileReader_getInput();
	while (!fileReader.endReached) {
		FileReader_readUntilDelim(&fileReader, "\n");

		int from;
		ASSERT(FileReader_readNextInt(&fileReader, &from), "Failed to read node");
		ASSERT(MAX_NODE_CAPACITY > from, "MAX_NODE_CAPACITY too small");
		node_count_max = max(node_count_max, from);

		int to;
		while (FileReader_readNextInt(&fileReader, &to)) {
			ASSERT(node_connection_count[from] < MAX_NODE_CONNECTIONS, "MAX_NODE_CONNECTIONS too small");
			ASSERT(node_connection_count[to] < MAX_NODE_CONNECTIONS, "MAX_NODE_CONNECTIONS too small");
			node_connections[from][node_connection_count[from]++] = to;
			node_connections[to][node_connection_count[to]++] = from;
			node_count_max = max(node_count_max, to);
		}
	}

	for (int i = 0; i <= node_count_max; i++) {
		node_positions[i].root = -1;
	}

	// set_root(1, 11, 20);
	// set_root(2, 10, 22);
	//// set_root(3, 12, 20); // ignore - if a rooted is adjacent to another, the result is non-inverted.
	// set_root(5, 11, 22);

	set_root(1, 47, 30);
	set_root(2, 29, 59);
	set_root(3, 56, 35);

	unfold_positions();

	print_node(7);
	print_node(2026);
}