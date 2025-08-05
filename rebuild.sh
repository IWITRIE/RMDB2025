# rm -r build
# rm -r rmdb_client/build
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make rmdb -j16
cd ..
cd rmdb_client
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make rmdb_client -j16