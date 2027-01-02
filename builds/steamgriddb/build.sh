# shellcheck shell=bash disable=SC2154
# The program of BathynomOS that finds covers on SteamGridDB, with the crates that it holds.

install_tools rust

fetch bathynomos https://github.com/bathynomos/bathynomos/archive/@COMMIT@.tar.gz \
    @SHA256@
export CARGO_HOME=$work/cargo
export RUSTFLAGS="--remap-path-prefix=$work=."
package=(--locked --package bathynomos-steamgriddb)
cargo build "${package[@]}" --release
install -D --target-directory="$output" target/release/bathynomos-steamgriddb
mkdir "$output/licences"
cp LICENSE "$output/licences/GPL-3.0-or-later.txt"

# The crates of others, each checked against Cargo.lock as it came.
cargo tree "${package[@]}" --edges normal,build --prefix none --format '{p}' |
    grep --invert-match "(/" | sort --unique | while read -r name version _; do
    crate=$name-${version#v}
    cp "$CARGO_HOME"/registry/cache/*/"$crate.crate" "$used"
    cd "$CARGO_HOME"/registry/src/*/"$crate"
    licences "$crate" @(LICEN[CS]E|COPYING|COPYRIGHT|NOTICE)*
done
