#!/bin/sh
# Build this fork into ~/.local and install the sunset-shelf bars.
# The system sfwbar package is left alone.
set -eu
rice=$(cd "$(dirname "$0")" && pwd)
repo=$(dirname "$rice")
cfg=$HOME/.config/sfwbar/sunset-shelf
start=$HOME/.local/bin/sfwbar-switch

[ -d "$repo/build" ] || meson setup "$repo/build" "$repo" --prefix="$HOME/.local"
meson install -C "$repo/build"

mkdir -p "$cfg" "$HOME/.local/bin"
stamp=$(date +%Y%m%d-%H%M%S)
for f in "$cfg/bars.config" "$cfg"/*.svg "$start"; do
  if [ -e "$f" ]; then cp "$f" "$f.bak-$stamp"; fi
done
cp "$rice"/*.svg "$cfg/"
sed "s#/home/bananad#$HOME#g" "$rice/bars.config" > "$cfg/bars.config"

# autostart already runs sfwbar-switch, so it now just starts the one bar process
cat > "$start" <<'END'
#!/bin/sh
exec "$HOME/.local/bin/sfwbar" -f "$HOME/.config/sfwbar/sunset-shelf/bars.config"
END
chmod +x "$start"
echo "Done. Backups end in .bak-$stamp"
