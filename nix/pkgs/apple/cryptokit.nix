# cryptokit.nix - CryptoKit.framework: Apple's open-source swift-crypto built as the CryptoKit module, over its BoringSSL,
# with the Secure Enclave types PureDarwin adds, installed as /System/Library/Frameworks/CryptoKit.framework
# Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
{ stdenv
, lib
, fetchFromGitHub
, swiftToolchain
, nativeLd
, swiftRuntime
, swiftSupplemental
, swiftFoundation
, swiftFoundationOverlay
, swiftSysroot
, python3
, targetTriple ? "x86_64-apple-darwin20.4"
  # src/Frameworks/CryptoKit
, src
}:

let
  arch = if lib.hasPrefix "arm64" targetTriple then "arm64" else "x86_64";
  platdef = lib.optionalString (arch == "arm64") "-Xcc -DXNU_PLATFORM_MacOSX=1";
  swiftSrc = fetchFromGitHub {
    owner = "swiftlang";
    repo = "swift";
    rev = "swift-6.4.4-RELEASE";
    hash = "sha256-lfgmY0h9E0gZnEprciLF2O+Nr6HUPFrWUpLiBbQtrMw=";
  };
  # the CryptoKit API, Apache-2.0, with BoringSSL under its OpenSSL/ISC licences
  swiftCrypto = fetchFromGitHub {
    owner = "apple";
    repo = "swift-crypto";
    # the swift-crypto the Swift packages build Crypto from, which re-exports this CryptoKit as on macOS
    rev = "5.4.0";
    hash = "sha256-lQl8eHt5hJyGo+jrwVBGFInLAcSTuPLsmNX9LcL4t8o=";
  };
  installName = "/System/Library/Frameworks/CryptoKit.framework/Versions/A/CryptoKit";
in
stdenv.mkDerivation {
  pname = "puredarwin-cryptokit";
  version = "0.1";

  dontUnpack = true;
  dontFixup = true;
  nativeBuildInputs = [ python3 ];

  buildPhase = ''
    runHook preBuild
    export HOME=$TMPDIR
    W=$TMPDIR/w
    STAGE=$W/stage
    mkdir -p $STAGE
    ln -s ${swiftSysroot} $W/MacOSX14.5.sdk
    for d in ${swiftRuntime.dev} ${swiftRuntime} ${swiftSupplemental.dev} ${swiftSupplemental} ${swiftFoundation.dev} ${swiftFoundation} ${swiftFoundationOverlay.dev} ${swiftFoundationOverlay}; do
      cp -rT --no-preserve=mode $d/usr/lib/swift $STAGE
    done
    RES=$W/res
    mkdir -p $RES
    ln -s $STAGE $RES/macosx
    ln -s $STAGE/shims $RES/shims
    ln -s ${swiftToolchain}/lib/swift/clang $RES/clang
    ln -s ${swiftSrc}/apinotes $RES/apinotes
    printf '%s\n' 'extern module SwiftShims "shims/module.modulemap"' 'extern module _SwiftConcurrencyShims "shims/module.modulemap"' 'extern module SwiftOverlayShims "shims/module.modulemap"' > $RES/module.modulemap

    # BoringSSL: the C++ sources and the x86_64/arm64 Apple assembly its CMake list names, less the Windows-only ones
    CS=${swiftCrypto}/Sources
    python3 - $CS/CCryptoBoringSSL/CMakeLists.txt ${arch} > $W/csrc.txt <<'PY'
import re, sys
text = open(sys.argv[1]).read()
arch = sys.argv[2]
main = re.search(r'add_library\(CCryptoBoringSSL STATIC(.*?)\)', text, re.S).group(1).split()
plat = 'amd64|x86_64' if arch == 'x86_64' else 'arm64|aarch64'
block = re.search(r'if\(CMAKE_SYSTEM_NAME STREQUAL Darwin AND CMAKE_SYSTEM_PROCESSOR MATCHES "' + re.escape(plat) + r'"\)\s*target_sources\(CCryptoBoringSSL PRIVATE(.*?)\)', text, re.S)
extra = block.group(1).split() if block else []
for f in main + extra:
    f = f.strip('"')
    if f.startswith('$<'):
        if 'NOT:$<PLATFORM_ID:Windows>' not in f:
            continue
        f = f.rsplit(':', 1)[1].rstrip('>')
    if f.endswith(('.c', '.cc', '.S')):
        print(f)
PY
    mkdir -p $W/obj
    n=0
    for f in $(cat $W/csrc.txt); do
      n=$((n + 1))
      case $f in
        *.cc) lang="-x c++ -std=c++17 -fno-exceptions -fno-rtti" ;;
        *) lang="" ;;
      esac
      ${swiftToolchain}/bin/clang -c $lang -target ${arch}-apple-macosx14.0 -isysroot $W/MacOSX14.5.sdk -O2 -fPIC -fvisibility=hidden \
        -I $CS/CCryptoBoringSSL/include -Wno-everything $CS/CCryptoBoringSSL/$f -o $W/obj/b$n.o
    done
    # XKCP, the Keccak permutation SHA-3 and the ML-KEM and ML-DSA keys use, and its shims
    for f in KeccakHash KeccakP-1600-opt64 KeccakSponge SimpleFIPS202; do
      ${swiftToolchain}/bin/clang -c -target ${arch}-apple-macosx14.0 -isysroot $W/MacOSX14.5.sdk -O2 -fPIC -fvisibility=hidden \
        -I $CS/CXKCP/include -I $CS/CXKCP/FIPS202-opt64 -Wno-everything $CS/CXKCP/FIPS202-opt64/$f.c -o $W/obj/x-$f.o
    done
    ${swiftToolchain}/bin/clang -c -target ${arch}-apple-macosx14.0 -isysroot $W/MacOSX14.5.sdk -O2 -fPIC -fvisibility=hidden \
      -I $CS/CXKCPShims/include -I $CS/CXKCP/include -Wno-everything $CS/CXKCPShims/shims.c -o $W/obj/xkcp-shims.o

    # the Swift sources of Crypto and its BoringSSL wrapper become one module, named CryptoKit.
    # Each source re-exports CryptoKit where there is one, which this module is, so that is turned off.
    # Each imports FoundationEssentials where there is one, which macOS has not: CryptoKit imports
    # Foundation instead, as it does there, which also brings in Darwin (memset_s and the like).
    # The wrapper's API stays inside the module (package), as Apple's CryptoKit has none of it; where
    # Crypto repeats the wrapper's helpers (random bytes, Data from a span) the wrapper's are kept, and
    # inlinable initializers are not inlined, as a library-evolution module cannot assign the fields of a resilient struct from one
    mkdir -p $W/swift
    python3 - $CS $W/swift <<'PY'
import os, re, sys
src, out = sys.argv[1], sys.argv[2]
n = 0
for top in ('Crypto', 'CryptoBoringWrapper'):
    for root, dirs, files in sorted(os.walk(os.path.join(src, top))):
        for name in sorted(files):
            if not name.endswith('.swift') or (top == 'CryptoBoringWrapper' and name == 'Data+Span.swift'):
                continue
            lines = open(os.path.join(root, name)).read().split('\n')
            if name == 'RNG_boring.swift':
                kept, skip = [], False
                for line in lines:
                    if line.startswith('extension UnsafeMutableRawBufferPointer') or line.startswith('extension OutputRawSpan'):
                        skip = True
                        if kept and kept[-1].startswith('@available'):
                            kept.pop()
                        continue
                    if skip:
                        if line == '}':
                            skip = False
                        continue
                    kept.append(line)
                lines = kept
            result = []
            for i, line in enumerate(lines):
                if line.strip() == 'import CryptoBoringWrapper':
                    continue
                if line.strip() in ('#if canImport(CryptoKit)', '#if canImport(FoundationEssentials)'):
                    line = '#if false'
                line = re.sub(r'\bCrypto\.', 'CryptoKit.', line)
                if top == 'CryptoBoringWrapper':
                    line = re.sub(r'^(\s*(?:@\w+(?:\([^)]*\))?\s+)*)public\b', r'\1package', line)
                if line.strip() == '@inlinable':
                    j = i + 1
                    while j < len(lines) and lines[j].strip().startswith('@'):
                        j += 1
                    decl = lines[j] if j < len(lines) else str()
                    if re.search(r'\binit\b', decl):
                        near = [l.strip() for l in lines[max(0, i - 3):j]]
                        if re.search(r'\b(public|open)\b', decl) or '@usableFromInline' in near:
                            continue
                        line = line.replace('@inlinable', '@usableFromInline')
                result.append(line)
            n += 1
            open(os.path.join(out, 's%d-%s' % (n, name.replace(' ', '_'))), 'w').write('\n'.join(result))
PY
    cp ${src}/*.swift $W/swift/

    FW=$W/CryptoKit.framework/Versions/A
    mkdir -p $FW/Modules/CryptoKit.swiftmodule $FW/Resources
    ${swiftToolchain}/bin/swiftc -target ${arch}-apple-macosx14.0 -sdk $W/MacOSX14.5.sdk -resource-dir $RES \
      -parse-as-library -enable-library-evolution -O -swift-version 5 -Xcc -U__OPTIMIZE__ ${platdef} \
      -Xfrontend -disable-availability-checking -no-verify-emitted-module-interface \
      -module-cache-path $W/mcache -I $STAGE -I $STAGE/_FoundationCShims -I $CS/CCryptoBoringSSL/include -I $CS/CXKCP/include -I $CS/CXKCPShims/include \
      -D CRYPTO_IN_SWIFTPM -D CRYPTO_IN_SWIFTPM_FORCE_BUILD_API -package-name swift_crypto -enable-experimental-feature Lifetimes -F ${swiftFoundationOverlay}/System/Library/Frameworks -L $STAGE \
      -Xlinker -dylib_file -Xlinker /System/Library/Frameworks/Combine.framework/Versions/A/Combine:${swiftFoundationOverlay}/System/Library/Frameworks/Combine.framework/Versions/A/Combine \
      -ld-path=${nativeLd}/bin/ld -module-name CryptoKit \
      -emit-module -emit-module-path $FW/Modules/CryptoKit.swiftmodule/${arch}-apple-macos.swiftmodule \
      -emit-module-interface-path $FW/Modules/CryptoKit.swiftmodule/${arch}-apple-macos.swiftinterface \
      -emit-library -o $FW/CryptoKit \
      -Xlinker -install_name -Xlinker ${installName} \
      -Xlinker -compatibility_version -Xlinker 1.0.0 -Xlinker -current_version -Xlinker 1.0.0 \
      $W/swift/*.swift $W/obj/*.o -lc++
    cp ${src}/Info.plist $FW/Resources/Info.plist
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall
    d=$out/System/Library/Frameworks/CryptoKit.framework
    mkdir -p $d
    cp -a $W/CryptoKit.framework/Versions $d/
    ln -s A $d/Versions/Current
    ln -s Versions/Current/CryptoKit $d/CryptoKit
    ln -s Versions/Current/Modules $d/Modules
    ln -s Versions/Current/Resources $d/Resources
    runHook postInstall
  '';

  passthru.licenceSrcs = [ swiftCrypto ];

  meta = {
    description = "CryptoKit framework for PureDarwin";
    license = with lib.licenses; [ asl20 openssl isc mpl20 bsd2 ];
    platforms = lib.platforms.unix;
  };
}
