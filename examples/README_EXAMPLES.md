# Examples Directory - Quick Start Guide

## 🚀 Quick Start

This directory contains comprehensive code examples for network monitoring programming with both C and Python. Each example includes detailed documentation and step-by-step tutorials.

## 📁 Directory Structure

```
examples/
├── README.md                    # Main examples guide
├── README_EXAMPLES.md           # This quick start guide
│
├── c_examples/                  # C programming examples
│   ├── packet_capture/          # libpcap packet capture
│   ├── data_structures/         # Hash tables, memory pools
│   ├── protocol_parsers/        # Protocol parsing
│   └── argus_integration/       # Argus library integration
│
├── python_examples/             # Python programming examples
│   ├── packet_analysis/         # Scapy packet analysis
│   ├── data_processing/         # Pandas/NumPy data analysis
│   ├── machine_learning/        # ML for network traffic
│   └── argus_python_api/        # Argus Python bindings
│
└── tutorials/                   # Cross-language tutorials
    ├── getting_started.md       # Complete beginner guide
    ├── network_monitoring_basics.md # Fundamental concepts
    └── performance_optimization.md # Performance tuning
```

## 🎯 Choose Your Learning Path

### 👶 Complete Beginner
1. Start with `tutorials/getting_started.md`
2. Run `c_examples/packet_capture/basic_pcap.c`
3. Try `python_examples/packet_analysis/basic_scapy.py`

### 🔧 C Programmer
1. Read `c_examples/README.md`
2. Build packet capture examples: `cd c_examples/packet_capture && make`
3. Study data structures: `cd ../data_structures && make hash_table`

### 🐍 Python Developer
1. Read `python_examples/README.md`
2. Install dependencies: `pip install -r python_examples/packet_analysis/requirements.txt`
3. Run packet analysis: `cd python_examples/packet_analysis && python basic_scapy.py`

### 🎓 Advanced Developer
1. Study `tutorials/performance_optimization.md`
2. Explore multi-threading examples
3. Work on machine learning applications

## ⚡ 5-Minute Quick Demo

### C - Basic Packet Capture
```bash
cd c_examples/packet_capture
make basic_pcap
sudo ./basic_pcap -c 5  # Capture 5 packets
```

### Python - Packet Analysis
```bash
cd python_examples/packet_analysis
pip install scapy
sudo python basic_scapy.py -c 5  # Capture 5 packets
```

## 📚 What You'll Learn

### C Programming
- **libpcap**: Network packet capture
- **Data Structures**: Hash tables, memory pools
- **Multi-threading**: Concurrent packet processing
- **Protocol Parsing**: TCP, UDP, HTTP, DNS
- **Performance**: Optimization techniques

### Python Programming
- **Scapy**: Packet manipulation and analysis
- **Data Analysis**: Pandas, NumPy for flow data
- **Machine Learning**: Traffic classification, anomaly detection
- **Visualization**: Matplotlib, Plotly for network graphs
- **Integration**: Argus Python API

### Core Concepts
- **Network Protocols**: TCP/IP, Ethernet, application layers
- **Flow Tracking**: 5-tuple flow identification
- **Performance**: Memory management, CPU optimization
- **Security**: Input validation, privilege management

## 🛠️ Prerequisites

### System Requirements
- Linux/macOS (Windows via WSL2)
- 4GB+ RAM
- Root privileges for packet capture

### C Development
```bash
# Ubuntu/Debian
sudo apt-get install build-essential libpcap-dev

# CentOS/RHEL
sudo yum install gcc make libpcap-devel

# macOS
brew install gcc libpcap
```

### Python Development
```bash
# Python 3.7+ and pip
python3 -m venv venv
source venv/bin/activate

# Install dependencies
pip install scapy numpy pandas matplotlib
```

## 🏃‍♂️ First Exercise

1. **Capture Packets**: Run the basic capture examples
2. **Analyze Output**: Look at protocol distributions
3. **Modify Code**: Add your own protocol parser
4. **Build Project**: Combine multiple examples

## 🔧 Common Commands

### C Examples
```bash
cd c_examples
make                    # Build all examples
make run                # Build and run
make debug              # Debug build
make clean              # Clean build files
```

### Python Examples
```bash
cd python_examples
pip install -r packet_analysis/requirements.txt
python packet_analysis/basic_scapy.py
```

## 📊 Sample Output

### C Packet Capture
```
=== Basic Packet Capture Example ===
Using device: eth0
Capturing 5 packets...

=== Packet #1 ===
Timestamp: Thu Jan 11 15:30:45 2024
  Ethernet Header:
    Source MAC: aa:bb:cc:dd:ee:ff
    Destination MAC: 00:11:22:33:44:55
    Ether Type: 0x0800 (IPv4)
    IP Header:
      Protocol: 6 (TCP)
      Source IP: 192.168.1.100
      Destination IP: 8.8.8.8
```

### Python Analysis
```
=== COMPREHENSIVE NETWORK ANALYSIS REPORT ===
Total Packets: 5
Capture Duration: 2.15 seconds
Average Rate: 2.33 packets/sec

PROTOCOL DISTRIBUTION:
TCP         :     4 ( 80.0%)
UDP         :     1 ( 20.0%)
```

## 🎯 Learning Goals

### After Completing These Examples:

✅ **Capture Network Traffic** - Use libpcap/Scapy for packet capture
✅ **Parse Protocols** - Understand TCP/IP, HTTP, DNS structures
✅ **Track Flows** - Implement 5-tuple flow identification
✅ **Optimize Performance** - Apply memory management and threading
✅ **Analyze Data** - Use Python for statistical analysis
✅ **Visualize Traffic** - Create graphs and dashboards
✅ **Build Tools** - Develop custom monitoring applications

## 🆘 Need Help?

### Common Issues
1. **Permission Denied**: Use `sudo` for packet capture
2. **libpcap Not Found**: Install development packages
3. **Python Dependencies**: Use virtual environment
4. **Compilation Errors**: Check GCC version and libraries

### Get Support
- Read the tutorial files in `tutorials/`
- Check inline code comments
- Review the troubleshooting sections
- Join network monitoring communities

## 🗺️ Next Steps

1. **Complete Tutorials**: Work through all tutorial files
2. **Modify Examples**: Add your own features
3. **Build Projects**: Create complete monitoring tools
4. **Contribute**: Share your improvements
5. **Explore**: Study the main Argus source code

## 📈 Progress Tracking

- [ ] Complete getting started tutorial
- [ ] Run basic C capture example
- [ ] Run basic Python analysis example
- [ ] Study data structure examples
- [ ] Try protocol parsing examples
- [ ] Experiment with performance optimization
- [ ] Build a complete project

---

**Ready to start?** Jump into `tutorials/getting_started.md` for the complete beginner's guide! 🚀