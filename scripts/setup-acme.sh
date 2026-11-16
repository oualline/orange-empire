if [[ "$-" == *x* ]]; then
    # "set -x is enabled"
    DEBUG=-x
else
    # "set -x is not enabled"
    DEBUG=""
fi

if [ ! -f common.done ] ; then
    bash $DEBUG common.sh
fi

mkdir -p /etc/rc_keymaps
cp car.mp3.toml /etc/rc_keymaps 
apt-get -qq -y -o=Dpkg::Use-Pty=0 install vim i2c-tools libusb-1.0-0-dev libgpiod-dev mpg321 fbi screen rsync ir-keytable lirc
mkdir -p /etc/lirc
cp lirc_options.conf /etc/lirc/lirc_options.conf 
cp ge.lircd.conf mp3.lircd.conf /etc/lirc/lircd.conf.d
rm -f /etc/lirc/lircd.conf.d/devinput*conf
cat >>/boot/config.txt <<EOF
dtoverlay=gpio-ir,gpio_in_pin=18
EOF
#@@cp /etc/lirc/lircd.conf.dist /etc/lirc/lircd.conf

sed -i -e 's/autologin pi/autologin garden/' /etc/systemd/system/autologin@.service
#@@systemctl set-default multi-user.target
#@@ln -fs /etc/systemd/system/autologin@.service /etc/systemd/system/getty.target.wants/getty@tty1.service
#@@cp autologin.conf /etc/systemd/system/getty@tty1.service.d/autologin.conf
systemctl daemon-reload

systemctl enable lircd.service
systemctl start lircd.service

# 
# Do not make the garden programs on the acme
#su -c "(cd /home/dev/orange/programs/production;make;make install)" dev

su -c "(cd /home/dev/orange/programs/acme/acme;make -i install)" dev
usermod -a -G video pi
usermod -a -G video garden
usermod -a -G video dev

usermod -a -G audio pi
usermod -a -G audio garden
usermod -a -G audio dev

echo "You must reboot in order to get IR to work"
