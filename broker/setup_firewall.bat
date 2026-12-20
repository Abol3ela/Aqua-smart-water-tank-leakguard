
@echo off
echo Opening Windows Firewall ports for Local Mosquitto MQTT Broker...

netsh advfirewall firewall add rule name="Mosquitto MQTT 1883" dir=in action=allow protocol=TCP localport=1883 profile=any
netsh advfirewall firewall add rule name="Mosquitto WS 9001" dir=in action=allow protocol=TCP localport=9001 profile=any

echo Done! Ports 1883 (TCP) and 9001 (WebSockets) are now open.
pause
