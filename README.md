# mono_ballistic_abp25
[ABPCE25] Proyecto de Videojuegos del grupo Mono Ballistic de ABP 2025/26


yay -S stb
sudo pacman -Syu glew glfw mesa
sudo pacman -S assimp
ip addr | grep "inet " | grep -v "127.0.0.1"
# para asignar ip en switch sin 
sudo ip addr add 192.168.0.1/24 dev enp4s0
sudo ip addr add 192.168.0.2/24 dev enp4s0
sudo systemctl stop NetworkManager
sudo ip route add 192.168.0.2/24 dev enp3s0f3u2u1 
sudo ip addr flush dev enp4s0 
sudo systemctl start NetworkManager
