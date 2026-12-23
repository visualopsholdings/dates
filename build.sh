
echo "Building rel"

cmake -S . -B build && cmake --build build -j8
