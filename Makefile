.PHONY: all install uninstall clean

all:
	mkdir build
	cd build && cmake ..
	cd build && make -j$(nproc)

install:
	$(MAKE) -f build/Makefile install
	ln -s $(realpath activity-network-switcher.service) /etc/systemd/user/activity-network-switcher.service

uninstall:
	rm /etc/systemd/user/activity-network-switcher.service
	rm /usr/local/bin/ActivityNetworkSwitcher
	rm -r /usr/local/etc/activity-network-switcher

clean:
	rm -rf build
