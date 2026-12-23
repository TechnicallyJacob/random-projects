This project is similar to "grep" and "ripgrep" which are log ingestion tools.

Its is a CLI tool that parses 1GB+ server log files (like Nginx or SSH auth logs) and it filters by error codes or IP addresses and outputs summary statistics.

The concepts that will be covered are as listed: 
 - File I/O
 - std::string_view (avoiding heap alloc)
 - std::unordered_map
 - move semantics
 - compiler optimization flags (-02, -03)

I will benchmark naive "std::getline" + "std::string" parsing against memory-mapped I/O (nmap / MapViewOfFile) with "std::string_view". The goal is to process 1GB in under 1 second