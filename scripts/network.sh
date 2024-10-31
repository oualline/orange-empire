if [ ! -f /mnt/usb/part2.tar.gz ] ; then
    echo "File /mnt/usb/part2.tar.gz must be there"
    exit 8
fi

if [ $PWD != /root/scripts ] ; then
    echo "Must be run from /root/scripts"
    exit 8
fi

# Note we keep garden.rules because it's used to identify the relay board on 
# the acme
time zcat /mnt/usb/part2.tar.gz | tar xvf - --touch ./root/etc

if [ ! -f /etc/wpa_supplicant/wpa_supplicant.conf.old ] ; then 
   mv /etc/wpa_supplicant/wpa_supplicant.conf /etc/wpa_supplicant/wpa_supplicant.conf.old ; 
fi

if [ ! -d /root/interfaces.d.old ] ; then 
    mv /etc/network/interfaces.d /etc/network/interfaces.d.old ; 
fi

mkdir -p /etc/network/interfaces.d 
cp ./root/etc/network/interfaces.d/wlan0 /etc/network/interfaces.d
cp ./root/etc/wpa_supplicant/wpa_supplicant.conf /etc/wpa_supplicant
ifdown wlan0
killall wpa_supplicant
ifup wlan0
sleep 10
timedatectl status
cp /usr/share/zoneinfo/America/Los_Angeles /etc/localtime
