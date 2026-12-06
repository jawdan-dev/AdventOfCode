#include <common/common.h>

#define MAX_NODE_CAPACITY	 2500
#define MAX_NODE_CONNECTIONS 50

int node_connections[MAX_NODE_CAPACITY][MAX_NODE_CONNECTIONS];
int node_connection_count[MAX_NODE_CAPACITY] = { 0 };
int node_count_max = 0;

#define SEEN_MAX MAX_NODE_CAPACITY
int seen[SEEN_MAX];

void _get_furthest(int node, int distance) {
	if (seen[node] <= distance && seen[node] != -1)
		return;
	seen[node] = distance;

	for (int i = 0; i < node_connection_count[node]; i++) {
		_get_furthest(node_connections[node][i], distance + 1);
	}
}
int get_furthest(int node) {
	printf("%i,", node);
	for (int i = 0; i < SEEN_MAX; i++)
		seen[i] = -1;
	_get_furthest(node, 0);
	int maximum = 0;
	for (int i = 0; i < SEEN_MAX; i++)
		maximum = max(maximum, seen[i]);
	return maximum;
}

int get_center() {
	// Idea: the node with the least furthest node is the center. thank.

	int minimum = 0;
	int minimum_i = -1;
	for (int i = 0; i < node_count_max; i++) {
		int furthest = get_furthest(i);
		if (furthest == 0)
			continue;
		if (furthest >= minimum && minimum_i != -1)
			continue;

		minimum_i = i;
		minimum = furthest;
	}
	printf("\n");

	return minimum_i;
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

	int center = get_center();
	printf("Center: %i\n", center);
}