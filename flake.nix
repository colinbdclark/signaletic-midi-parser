{
  description = "signaletic-midi-parser development tools";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";
  };

  outputs =
    { nixpkgs, ... }:
    let
      lib = nixpkgs.lib;

      devSystems = [
        "aarch64-darwin"
        "aarch64-linux"
        "x86_64-linux"
      ];
      forAllSystems = lib.genAttrs devSystems;
      pkgsFor = system: nixpkgs.legacyPackages.${system};
    in
    {
      formatter = forAllSystems (system: (pkgsFor system).nixfmt-tree);

      devShells = forAllSystems (
        system:
        let
          pkgs = pkgsFor system;

          # On macOS 27, LLVM 21's AddressSanitizer hangs at startup, so the host tests build with LLVM 22.
          mkShell =
            if pkgs.stdenv.hostPlatform.isDarwin then
              pkgs.mkShell.override { stdenv = pkgs.llvmPackages_22.stdenv; }
            else
              pkgs.mkShell;

          # On Linux, the shell provides only Clang's clang and clang++ commands so that GCC remains the default C and C++ compiler.
          clangCommands = pkgs.runCommand "clang-commands" { } ''
            mkdir -p $out/bin
            ln -s ${pkgs.llvmPackages_22.clang}/bin/clang $out/bin/clang
            ln -s ${pkgs.llvmPackages_22.clang}/bin/clang++ $out/bin/clang++
          '';

          picoSdk = pkgs.pico-sdk.override { withSubmodules = true; };
        in
        lib.optionalAttrs (lib.meta.availableOn pkgs.stdenv.hostPlatform pkgs.gcc-arm-embedded) {
          default = mkShell {
            packages = [
              pkgs.cbmc
              pkgs.cmake
              pkgs.cppcheck
              pkgs.gcc-arm-embedded
              pkgs.git
              pkgs.just
              pkgs.llvmPackages_22.clang-tools
              pkgs.llvmPackages_22.llvm
              pkgs.picotool
            ]
            ++ lib.optionals pkgs.stdenv.hostPlatform.isLinux [ clangCommands ];
            PICO_SDK_PATH = "${picoSdk}/lib/pico-sdk";
            PICO_TOOLCHAIN_PATH = "${pkgs.gcc-arm-embedded}";
            picotool_DIR = "${pkgs.picotool}/lib/cmake/picotool";
          };
        }
      );
    };
}
