Vagrant.configure("2") do |config|
  config.vm.box = "bento/debian-12"
  config.vm.hostname = "ftstrace"

  config.vm.provider "virtualbox" do |vb|
    vb.name   = "ft_strace"
    vb.memory = 4096
    vb.cpus   = 4
  end

  # Le repo vit dans $HOME, la VM le voit dans /home/vagrant/ft_strace
  config.vm.synced_folder ".", "/home/vagrant/ft_strace"

  config.vm.provision "shell", inline: <<-SHELL
    apt-get update
    apt-get install -y build-essential gcc-multilib g++-multilib \
                       gdb strace ltrace git vim man-db manpages-dev \
                       linux-headers-$(uname -r)
  SHELL
end
