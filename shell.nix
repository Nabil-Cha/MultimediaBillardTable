# A nix shell that can be used for the tracking module.
let 
  pkgs = import <nixpkgs> { };
  packages = with pkgs; [
    jdk21
    gradle
    protobuf
  ];
in
  pkgs.mkShell {
    buildInputs = packages;
    LD_LIBRARY_PATH = "${pkgs.lib.makeLibraryPath packages}";
  }
