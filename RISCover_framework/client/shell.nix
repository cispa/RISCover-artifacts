{ arch, pkgs ? (import ./nix/get-pkgs.nix) }@args:

let
  pkgsCross = (import ./nix/get-pkgs-cross.nix { inherit pkgs arch; });
  pkgsCrossStatic = pkgsCross.pkgsStatic;
in
pkgsCrossStatic.mkShell {
  buildInputs = [
    (pkgsCrossStatic.musl.overrideAttrs (oldAttrs: {
      patches = oldAttrs.patches or [] ++ [ ./musl.patch ];
    }))

    pkgsCrossStatic.libarchive
    pkgsCrossStatic.zlib
  ];

  # bear for generating compile_commands.json
  nativeBuildInputs = [ pkgs.bear ];

  ARCH=arch;
}
