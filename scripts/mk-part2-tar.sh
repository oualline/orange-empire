rm -rf /tmp/root
mkdir -p /tmp/root/etc/wpa_supplicant
mkdir -p /tmp/root/etc/udev/rules.d
mkdir -p /tmp/root/etc/network
mkdir -p /tmp/root/scripts

cp ../production/signal-prog/udev/99-garden.rules /tmp/root/etc/udev/rules.d
cp ../../private/wpa_supplicant.conf /tmp/root/etc/wpa_supplicant
cp ../../private/password.sh /tmp/root/scripts
cp -r * /tmp/root/scripts
mv /tmp/root/scripts/interfaces.d /tmp/root/etc/network/interfaces.d

#mv ../../private/network /tmp/root/etc/network

HOME_DIR=`(cd ../../../../..;pwd)`
tar cf ../../../../../../part2.tar.gz --exclude ./home/pi/orange/programs --gzip -C /tmp ./root -C $HOME_DIR ./home
