CC = gcc
CFLAGS = -Wall 

.PHONY: all clean city_manager city_hub monitor_reports scorer

all: city_manager city_hub monitor_reports scorer

city_manager:
	$(CC) $(CFLAGS) \
	-Icity_manager/include \
	city_manager/src/main.c \
	city_manager/src/report.c \
	city_manager/src/commands.c \
	city_manager/src/utils.c \
	-o city_manager/city_manager

city_hub:
	$(CC) $(CFLAGS) \
	-Icity_hub/include \
	city_hub/src/main.c \
	city_hub/src/commands.c \
	-o city_hub/city_hub

monitor_reports:
	$(CC) $(CFLAGS) \
	-Imonitor_reports/include \
	monitor_reports/src/main.c \
	monitor_reports/src/utils.c \
	-o monitor_reports/monitor_reports

scorer:
	$(CC) $(CFLAGS) \
	-Iscorer/include \
	-Icity_manager/include \
	scorer/src/main.c \
	scorer/src/utils.c \
	-o scorer/scorer

clean:
	rm -f city_manager/city_manager
	rm -f city_hub/city_hub
	rm -f monitor_reports/monitor_reports
	rm -f scorer/scorer