# Sample network.sh -- you need to customize
nmcli dev wifi list

##@@ move to private
nmcli radio wifi on
nmcli connection delete MySSID
nmcli dev wifi connect MySSID password MyPassword
nmcli dev wifi connect MySSID 

