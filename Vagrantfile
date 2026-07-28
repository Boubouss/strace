Vagrant.configure("2") do |config|
  config.vm.box = "bento/debian-12"
  config.vm.hostname = "ftstrace"

  config.vm.provider "virtualbox" do |vb|
    vb.name   = "ft_strace"
    vb.memory = 2048
    vb.cpus   = 2
  end
  
  config.vm.synced_folder ".", "/home/vagrant/strace"
  
  config.vm.provision "shell", inline: <<-SHELL
    set -e
    apt-get update
    apt-get install -y build-essential gcc-multilib g++-multilib \
                       gdb strace ltrace git vim man-db manpages-dev
  SHELL
end
