{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-25.05";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils, ... }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = nixpkgs.legacyPackages.${system};
        pkgsCross = pkgs.pkgsCross.riscv64;
        pkgsStatic = pkgsCross.pkgsStatic;
      in
      {
        devShells.default = pkgsStatic.mkShell {
          nativeBuildInputs = [ pkgs.unzip ];
        };
      });
}
