#!/bin/bash

protoc --cpp_out=. --proto_path=./protos ./protos/*.proto

echo "Protobuf compilation completed."
#protoc --cpp_out=. message.proto