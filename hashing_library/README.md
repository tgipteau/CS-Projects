# Hashing library

Open addressing with linear probing, int keys and types only.

## Features 

- Opaque types  
- Operations : creation, destruction, upsert, read, delete, size 
- auto-resize based on load factor 
- handling of tombstone flooding via resizing and tracking of dead cells 
- Made from scratch with no external library

## Testing

- Differential testing with list oracle 
- No benchmark yet 

## Sources
- MIT 6.006 : dynamic arrays and hashing fundamentals
- Sedgewick et Wayne, *Algorithms*, on linear probing 

