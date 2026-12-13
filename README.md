# Data Sentry
Intelligent Data Anomaly Detection Engine using C++ and Qt Widgets
# DataSentry
### Intelligent Data Anomaly Detection Engine

DataSentry is a C++17 and Qt Widgets-based desktop application designed to detect, analyze, and visualize anomalies in numerical datasets. It uses custom-built data structures and statistical techniques to identify unusual patterns and provide meaningful insights into data.

The application provides an interactive dashboard that allows users to import datasets, monitor anomaly detection, explore statistical information, and investigate relationships between unusual records.
## Project Overview
DataSentry analyzes numerical data and identifies observations that significantly deviate from recent patterns.

It uses a sliding-window statistical approach to calculate anomaly scores based on deviations from recent mean and standard deviation. Records exceeding a configurable threshold are flagged as anomalies.

The application also organizes and visualizes detected anomalies to help users understand unusual behavior in datasets
## Data Structures and Algorithms Implemented
One of the main objectives of DataSentry is to demonstrate the practical implementation of data structures and algorithms.

The project implements the following custom data structures:

Hash Map

Stores feature statistics using key-value mapping.

Binary Search Tree (BST)

Maintains feature values and supports ranking and percentile queries.

Min Heap

Maintains the top 10 highest anomaly scores.

Sliding Window

Stores recent observations and maintains running statistics.

Queue

Supports Breadth-First Search (BFS) traversal.

Graph

Represents relationships between anomalous records and identifies connected components.
## Technology Stack
Programming Language: C++17

Framework: Qt Widgets

IDE: Qt Creator

Build System: qmake

Version Control: Git and GitHub
## Project Team
Project Name: DataSentry

Project Type: Data Structures and Algorithms Semester Project

Team Members:

Hania Atiq

Maryam Ejaz Malik

Hifsa Eman
