#python3 resize.py
GARDEN=/mnt/usb/GARDEN

# Make sure we are using bash
if [ -z "$BASH_VERSION" ]; then
	    exec bash "$0" "$@"
fi

if [ $PWD != /root/scripts ] ; then
    echo "Must be run from /root/scripts"
    exit 8
fi

# Required for the old input controller
#cp ./root/etc/udev/rules.d/99-garden.rules /etc/udev/rules.d/

export DEBIAN_FRONTEND=noninteractive

time apt-get -qq    -o=Dpkg::Use-Pty=0 update;
time apt-get -qq -y -o=Dpkg::Use-Pty=0 upgrade;
     apt-get -qq -y -o=Dpkg::Use-Pty=0 install vim universal-ctags screen rsync git
/etc/init.d/ssh start

addgroup --gid 1004 garden
adduser --disabled-password --gecos "" --uid 1001 --gid 1004 garden
usermod -G input garden
usermod -G dialout garden
usermod -G gpio garden

addgroup --gid 1005 docent
adduser --disabled-password --gecos "" --uid 1002 --gid 1005 docent

addgroup --gid 1006 reboot
adduser --disabled-password --gecos "" --uid 1003 --gid 1006 reboot

addgroup --gid 1007 date
adduser --disabled-password --gecos "" --uid 1004 --gid 1007 date

addgroup --gid 1100 dev
adduser --disabled-password --gecos "" --uid 1100 --gid 1100 dev
usermod -G adm,audio,cdrom,dialout,games,gpio,i2c,input,netdev,plugdev,render,spi,sudo,users,video dev

cp 011_dev-nopasswd /etc/sudoers.d

bash ./password.sh

rsync -a $GARDEN/orange/home/ /home
for dir in date docent garden pi reboot dev ; do
    chown -R ${dir}:${dir} /home/$dir
done
touch common.done
rm -f /etc/ssh/sshd_config.d/rename_user.conf
