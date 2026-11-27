CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDFLAGS ?= -lm

SRCS    = src/main.c src/quicksort.c src/generator.c
TARGET  = quicksort_exp

.PHONY: all clean calibrate benchmark demo charts

all: $(TARGET)

$(TARGET): $(SRCS) src/metrics.h src/quicksort.h src/generator.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

calibrate: $(TARGET)
	./$(TARGET) --mode calibrate --reps 10 --m-list 5,10,15,20,30,50,75,100 --sizes 2000,15000,30000 --csv dados/calibracao_M.csv

benchmark: $(TARGET)
	./$(TARGET) --mode benchmark --m 50 --reps 10 --sizes 1000,5000,10000,50000 --seed 42 --csv dados/resultados_benchmark.csv --raw-csv dados/resultados_brutos.csv

demo: $(TARGET)
	./$(TARGET) --mode demo --m 50

charts:
	python scripts/gerar_graficos.py

clean:
	rm -f $(TARGET) $(TARGET).exe
