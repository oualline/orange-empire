python3 resize.py

if [ ! -f /mnt/usb/part2.tar.gz ] ; then
    echo "File /mnt/usb/part2.tar.gz must be there"
    exit 8
fi

if [ $PWD != /root/scripts ] ; then
    echo "Must be run from /root/scripts"
    exit 8
fi

#bash -x network.sh


# Required for the old input controller
#cp ./root/etc/udev/rules.d/99-garden.rules /etc/udev/rules.d/

export DEBIAN_FRONTEND=noninteractive

time apt-get -qq    -o=Dpkg::Use-Pty=0 update;
time apt-get -qq -y -o=Dpkg::Use-Pty=0 upgrade;
     apt-get -qq -y -o=Dpkg::Use-Pty=0 install vim 
update-rc.d ssh enable

addgroup --gid 1004 garden
adduser --disabled-password --gecos "" --uid 1001 --gid 1004 garden
usermod -G input garden
usermod -G dialout garden

addgroup --gid 1005 docent
adduser --disabled-password --gecos "" --uid 1002 --gid 1005 docent

addgroup --gid 1006 reboot
adduser --disabled-password --gecos "" --uid 1003 --gid 1006 reboot

addgroup --gid 1007 date
adduser --disabled-password --gecos "" --uid 1004 --gid 1007 date

bash ./password.sh

(cd /;time zcat /mnt/usb/part2.tar.gz | tar xf - --touch ./home)
for dir in date docent garden pi reboot ; do
    chown -R ${dir}:${dir} /home/$dir
done
su -c "(cd /home/pi/orange; git clone -q /mnt/usb/git programs)" pi
grep EDITOR /home/pi/.bashrc
if [ $? != 0 ]; then
    echo "export EDITOR=/usr/bin/vim" >>/home/pi/.bashrc
fi
