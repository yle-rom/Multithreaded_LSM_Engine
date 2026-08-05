#include <string.h>
#include "../engine/db.h"
#include "../engine/variant.h"
#include "bench.h"

#define DATAS ("testdb")

void _write_test(long int count, int r)
{
	int i;
	double cost;
	long long start,end;
	Variant sk, sv;
	DB* db;

	char key[KSIZE + 1];
	char val[VSIZE + 1];
	char sbuf[1024];

	memset(key, 0, KSIZE + 1);
	memset(val, 0, VSIZE + 1);
	memset(sbuf, 0, 1024);

	db = db_open(DATAS);

	start = get_ustime_sec();
	for (i = 0; i < count; i++) {
		if (r)
			_random_key(key, KSIZE);
		else
			snprintf(key, KSIZE, "key-%d", i);
		fprintf(stderr, "%d adding %s\n", i, key);
		snprintf(val, VSIZE, "val-%d", i);

		sk.length = KSIZE;
		sk.mem = key;
		sv.length = VSIZE;
		sv.mem = val;

		db_add(db, &sk, &sv);
		if ((i % 10000) == 0) {
			fprintf(stderr,"random write finished %d ops%30s\r", 
					i, 
					"");

			fflush(stderr);
		}
	}

	db_close(db);

	end = get_ustime_sec();
	cost = end -start;

	printf(LINE);
	printf("|Random-Write	(done:%ld): %.6f sec/op; %.1f writes/sec(estimated); cost:%.3f(sec);\n"
		,count, (double)(cost / count)
		,(double)(count / cost)
		,cost);	
}

void _read_test(long int count, int r)
{
	int i;
	int ret;
	int found = 0;
	double cost;
	long long start,end;
	Variant sk;
	Variant sv;
	DB* db;
	char key[KSIZE + 1];

	db = db_open(DATAS);
	start = get_ustime_sec();
	for (i = 0; i < count; i++) {
		memset(key, 0, KSIZE + 1);

		/* if you want to test random write, use the following */
		if (r)
			_random_key(key, KSIZE);
		else
			snprintf(key, KSIZE, "key-%d", i);
		fprintf(stderr, "%d searching %s\n", i, key);
		sk.length = KSIZE;
		sk.mem = key;
		ret = db_get(db, &sk, &sv);
		if (ret) {
			//db_free_data(sv.mem);
			found++;
		} else {
			INFO("not found key#%s", 
					sk.mem);
    	}

		if ((i % 10000) == 0) {
			fprintf(stderr,"random read finished %d ops%30s\r", 
					i, 
					"");

			fflush(stderr);
		}
	}

	db_close(db);

	end = get_ustime_sec();
	cost = end - start;
	printf(LINE);
	printf("|Random-Read	(done:%ld, found:%d): %.6f sec/op; %.1f reads /sec(estimated); cost:%.3f(sec)\n",
		count, found,
		(double)(cost / count),
		(double)(count / cost),
		cost);
}


void _wr_test(long int count, int r, int percentageW, int percentageR) {
   DB *db = db_open(DATAS);
   int writeCount = (count * percentageW) / 100;
   int readCount = (count * percentageR) / 100;
   char key[KSIZE + 1];
   char val[VSIZE + 1];

   printf(LINE1);
   printf("Starting combined write/read test...\n");
   printf("Write count: %d\n", writeCount);
   printf("Read count: %d\n", readCount);
   printf(LINE1);

    // Write phase
   long long startWrite = get_ustime_sec();
    for (int i = 0; i < writeCount; ++i) {
      memset(key, 0, KSIZE + 1);
      if (r)
	  _random_key(key, KSIZE);
      else
	  snprintf(key, KSIZE, "key-%d", i);
      fprintf(stderr, "%d adding %s\n", i, key);
      snprintf(val, VSIZE, "val-%d", i);
      Variant sk = { .length = KSIZE, .mem = key };
      Variant sv = { .length = VSIZE, .mem = val };
      db_add(db, &sk, &sv);
    }
    long long endWrite = get_ustime_sec();
    double writeCost = endWrite - startWrite;
    double writeAvgTime = writeCost / writeCount;
    double writeOpsPerSec = writeCount / writeCost;
    // Read phase
    long long startRead = get_ustime_sec();
    for (int i = 0; i < readCount; ++i) {
        memset(key, 0, KSIZE + 1);
        if (r)
            _random_key(key, KSIZE);
        else
            snprintf(key, KSIZE, "key-%d", i);
        fprintf(stderr, "%d searching %s\n", i, key);
        Variant sk = { .length = KSIZE, .mem = key };
        Variant sv;
        int ret = db_get(db, &sk, &sv);
        if (ret) {
            // Process or print the value if found
        } else {
            // Handle not found case
            printf("Key %s not found.\n", key);
        }
    }
    long long endRead = get_ustime_sec();
    double readCost = endRead - startRead;
    double readAvgTime = readCost / readCount;
    double readOpsPerSec = readCount / readCost;
    db_close(db);
    printf(LINE1);
    printf("Combined write/read test completed.\n");
    printf("Write phase statistics:\n");
    printf("  Total time: %.6f seconds\n", writeCost);
    printf("  Average time per operation: %.6f seconds\n", writeAvgTime);
    printf("  Estimated operations per second: %.1f ops/sec\n", writeOpsPerSec);
    printf("Read phase statistics:\n");
    printf("  Total time: %.6f seconds\n", readCost);
    printf("  Average time per operation: %.6f seconds\n", readAvgTime);
    printf("  Estimated operations per second: %.1f ops/sec\n", readOpsPerSec);
    printf(LINE1);    
}
