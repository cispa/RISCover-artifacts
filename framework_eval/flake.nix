{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-24.11";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };
        pkgsRiscv = pkgs.pkgsCross.riscv64;

        tex = pkgs.texlive.combine {
                inherit (pkgs.texlive)
                  scheme-small
                  latexmk
                  geometry
                  graphics
                  amsmath
                  amsfonts
                  adjustbox
                  xcolor;
        };
      in {
        devShell = pkgsRiscv.mkShell {
          nativeBuildInputs = [
            pkgs.jq
            pkgs.dpkg
            tex
            (pkgs.python3.withPackages (ps: with ps; [ pyyaml matplotlib tabulate
                                                       # Dependencies of framework
                                                       # TODO: make framework a python package that we can include here
                                                       xmltodict scipy gitpython capstone pwntools keystone-engine tblib
                                                     ]))
          ];
        };
      });
}
