# DevMate
* Custom cross-platform web server in C++ utilizing libwebsockets, managing raw HTTP request lifecycles, multipart form parsing, and session state from scratch
* Embedded a Python runtime directly into the C++ backend to handle JSON processing and OAuth integration.
* Wrote custom platform-specific wrappers for POSIX and Win32 APIs.
* Integrated a native SQLite3 database

Project was made during my second year, when the only programming language I know was C++, All of the things done in this project is done by me for the first time,
so did'nt how to them properly, I have to read documentations and apply them immediately as this poject was due in two weeks so most of the code is written wihtout
any refactoring and testing.

## So why I made these decision.
* The only language I was confident at was C++, and I was looking at the libwebsocket library for few days.
* Python was used beacuse most of c++ libraries for handling Auth were deprecated, making python the only option
* Made it cross platform because I wanted to run this on my Android device for convenience
* Use Sqlite because why not
