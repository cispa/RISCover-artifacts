{
  pkgs ? import <nixpkgs> {},
  pkgsVerilator ? (import (builtins.fetchTarball {
                              url = "https://github.com/NixOS/nixpkgs/archive/d1c3fea7ecbed758168787fe4e4a3157e52bc808.tar.gz";
                              sha256 = "sha256:0ykm15a690v8lcqf2j899za3j6hak1rm3xixdxsx33nz7n3swsyy";
                          }) { inherit (pkgs) system; }),
}:
with pkgs;
let
    # Verilator version 4.218
    verilator = pkgsVerilator.verilator;
    verilog = pkgs.verilog;

    xuantie-toolchain-tar = stdenv.mkDerivation {
      name = "xuantie-toolchain";
      src = ./Xuantie-900-gcc-elf-newlib-x86_64-V2.0.3-20210806.tar.gz;
      nativeBuildInputs = [ gnutar autoPatchelfHook libz ncurses5.out libgcc.lib ];
      installPhase = ''
        mkdir -p $out
        cd $out
        tar xf $src --strip-components=1
      '';
    };
    # NOTE: We need this toolchain because it has propietary extensions.
    xuantie-toolchain = xuantie-toolchain-tar;
in
pkgs.pkgsCross.riscv64.pkgsStatic.mkShell {
  nativeBuildInputs = [
    verilator
    verilog
  ];
  TOOL_EXTENSION="${xuantie-toolchain}/bin";
  shellHook = ''
    if ! [ -f shell.nix ]; then
      echo -e "\033[0;31mPlease enter the shell from the project root.\033[0m"
      exit 1
    fi
    export CODE_BASE_PATH=$(pwd)/C906_RTL_FACTORY;
  '';
}
