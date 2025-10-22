# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a research repository containing Argus network flow monitoring software (version 5.0.3). Argus is a comprehensive IP network transaction auditing tool that generates network flow data from network traffic streams. This repository contains two main components:

1. **argus-tesis/** - The Argus network sensor/server that processes raw packet data and generates flow records
2. **argus-clients-tesis/** - Client tools for reading, analyzing, and managing Argus data

## Build Commands

### Argus Server (argus-tesis/)
```bash
cd argus-tesis/
./configure
make
sudo make install
```

### Argus Clients (argus-clients-tesis/)
```bash
cd argus-clients-tesis/
./configure
make
sudo make install
```

## Dependencies

### Argus Server
- **libpcap** (required for packet capture) - version 1.10.4 recommended
- **flex/bison** (required for filter compilers)
- Standard build tools (autoconf, make, gcc)

### Argus Clients
- **flex/bison** (required for flow filter compilers)
- Standard build tools (autoconf, make, gcc)

### Python Library (optional)
- **python3-devel**
- **numpy** (`pip install numpy`)
- **libcurl-devel**

## Architecture Overview

### Argus Server Components (argus-tesis/argus/)
- **argus.c** - Main Argus server daemon
- **ArgusModeler.c/h** - Core network flow modeling engine
- **ArgusSource.c/h** - Packet capture and processing framework
- **ArgusOutput.c/h** - Flow record output management
- **ArgusEvents.c/h** - Event handling system
- Protocol parsers: ArgusTcp.c, ArgusUdp.c, ArgusIcmp.c, ArgusArp.c, etc.
- Support for various encapsulations: GRE, VxLAN, Geneve, etc.

### Argus Client Tools (argus-clients-tesis/clients/)
- **ra.c** - Basic Argus reader for displaying flow records
- **rabins.c** - Binary Argus data processing
- **racluster.c** - Flow clustering and aggregation
- **racount.c** - Flow counting and statistics
- **radium.c** - Argus data collection and distribution
- **ramanage.c** - Argus data management
- **ranonymize.c** - Data anonymization
- **rasort.c** - Flow record sorting
- **rastream.c** - Real-time streaming

### Python Interface (argus-clients-tesis/pythonlib/)
- **argusPython.c/h** - C extension for Python integration
- **setup.py** - Python package installation script
- SWIG interface files for binding C libraries to Python

## Testing

### Python Tests
```bash
cd argus-clients-tesis/pythonlib/test/
python3 test.py
python3 argusPython.test.py
```

### Bug Reporting Scripts
- **argus-tesis/bin/argusbug** - Generate bug reports for server issues
- **argus-clients-tesis/bin/argusclientbug** - Generate bug reports for client issues

## Development Workflow

1. **Make changes** to source files in either `argus-tesis/` or `argus-clients-tesis/`
2. **Build** using `make` in the respective directory
3. **Test** changes using appropriate client tools or Python library
4. **Use bug scripts** for reporting issues to mailing list

## Key Configuration Files

- **configure.ac** - Autoconf configuration for both packages
- **Makefile.in** - Makefile templates used by configure script
- **VERSION** - Contains current version (5.0.3)

## Common Usage Patterns

### Running Argus Server
```bash
sudo argus -i eth0 -w argus.data
```

### Reading Argus Data
```bash
ra -r argus.data
ra -r argus.data -t 2024/01/01
```

### Python Integration
```python
import argus
# Process argus data using Python API
```

## Important Notes

- This is network monitoring software and requires root privileges for packet capture
- The software has been ported to numerous Unix-like systems (Linux, BSD, macOS, etc.)
- Comprehensive network flow monitoring includes all network activity, not just IP traffic
- Supports real-time and historical analysis modes
- Bug reports should be sent to argus-info@lists.andrew.cmu.edu mailing list

## Support and Documentation

- Main website: http://openargus.org
- Documentation: http://qosient.com/argus
- Mailing list: argus-info@lists.andrew.cmu.edu