#!/usr/bin/fish

for img in ~/Images/*
    echo "image: $img "
    python3 proto.py $img
end
