# chjson - A C/C++ library for parsing hierarchical JSON #

This project defines a family of JSON-based languages, and a C and C++ reference implementation of a parsing library.

JSON is one of the most ubiquitous data definition languages across the industry. Its utility ranges from data serialization to configuration definitions. This project aims to 1) make JSON more usable as a configuration language, 2) define a new all-purpose markup language, and 3) provide an efficient reference parsing library.

1) In order to make JSON more usable as a configuration language, we define a family of JSON variants that become progressively more expressive and powerful ([Hierarchical JSON](./docs/hjson.md)).
2) We utilize our JSON language variants to define CTBL, a markup language analogous to XML, that can be used to define a tree structure of elements with JSON properties ([Compositional Tree Building Language (CTBL)](./docs/ctbl.md)).
3) We include a low-level parser implementation for all languages we define.

