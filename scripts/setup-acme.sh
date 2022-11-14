. common.sh

mkdir -p /etc/rc_keymaps
cp car.mp3.toml /etc/rc_keymaps 
apt-get -qq -y install vim i2c-tools libusb-1.0-0-dev wiringpi mpg321 fbi screen rsync ir-keytable lirc
find /etc/lirc -type f
mkdir -p /etc/lirc
cp lirc_options.conf /etc/lirc/lirc_options.conf 
#cp ge.lircd.conf mp3.lircd.conf /etc/lirc/lircd.conf.d
cp /mnt/usb/orange/home/pi/ir/new-conf/*.conf /etc/lirc/lircd.conf.d
rm -f /etc/lirc/lircd.conf.d/devinput*conf
cat >>/boot/config.txt <<EOF
dtoverlay=gpio-ir,gpio_in_pin=18
EOF
#cp /etc/lirc/lircd.conf.dist /etc/lirc/lircd.conf

sed -i -e 's/autologin pi/autologin garden/' /etc/systemd/system/autologin@.service
systemctl set-default multi-user.target
ln -fs /etc/systemd/system/autologin@.service /etc/systemd/system/getty.target.wants/getty@tty1.service
cp autologin.conf /etc/systemd/system/getty@tty1.service.d/autologin.conf
systemctl daemon-reload

systemctl enable lircd.service
systemctl start lircd.service

# 
# Do not make the garden programs on the acme
#su -c "(cd /home/pi/orange/programs/production;make;make install)" pi

su -c "(cd /home/pi/orange/programs/acme/acme;make -i install)" pi
usermod -a -G video pi
usermod -a -G video garden
usermod -a -G audio garden
usermod -a -G audio pi
echo "You must reboot in order to get IR to work"
