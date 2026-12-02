all:
	@echo Done

clean:
	@echo Done

install:
	sudo install -m 644 -o root -g root garden.service /etc/systemd/system/garden.service
	sudo systemctl daemon-reload
	sudo systemctl enable --now garden

