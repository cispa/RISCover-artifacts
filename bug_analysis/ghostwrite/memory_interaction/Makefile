all: conditions perf duplicate_mapping

conditions: conditions.c
	$(CC) conditions.c -march="rv64gvzve64x" -o conditions

perf: perf.c
	$(CC) perf.c -march="rv64gvzve64x" -o perf

duplicate_mapping: duplicate_mapping.c
	$(CC) duplicate_mapping.c -march="rv64gvzve64x" -o duplicate_mapping

clean:
	rm -f conditions perf duplicate_mapping
