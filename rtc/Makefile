FILES = rtc-i2c rtc-i2c.conf rtc-i2c.rules rtc-i2c.service

all:
	@echo Nothing to build

install: $(FILES)
	sudo mkdir -p /root/etc
	sudo cp $(FILES) /root/etc

clean:
	@echo Nothing to do
