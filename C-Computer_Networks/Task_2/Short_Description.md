# The Great Approximator

In this task, we implement **server and client programs** for a game called *The Great Approximator*.  

The goal of each player (represented by a client program) is to **best approximate a polynomial**  

\[
f(x) = \sum_{i=0}^{N} a_i x^i
\]  

of degree \(N\) at points that are **integer numbers from 0 to K**.  

Initially, the values of the approximating function \(\hat{f}\) are zero. Approximation is done by **adding a given value at a point specified by the client**, for example:  

For \(K = 3\) and the following addition commands:

- `4.5` at point `0`  
- `2` at point `2`  
- `3.75` at point `2`  

the values of the approximating function become:

- \(\hat{f}(0) = 4.5\)  
- \(\hat{f}(1) = 0\)  
- \(\hat{f}(2) = 5.75\)  
- \(\hat{f}(3) = 0\)  

The **player's score** is  

\[
\sum_{x=0}^{K} (\hat{f}(x) - f(x))^2
\]  

i.e., the sum of **squared deviations** from the expected value.  

Additional **penalties** are added to this value as described elsewhere.  

The game **ends after the server performs `M` additions**.

# Server and Client Launch Parameters

## Server

The server is launched with the command `approx-server` and the following parameters:

- `-p port` – server port number, an integer from 0 to 65535 in base 10, optional, default is 0.  
- `-k value` – value of the constant **K**, an integer from 1 to 10000 in base 10, optional, default is 100.  
- `-n value` – value of the constant **N**, an integer from 1 to 8 in base 10, optional, default is 4.  
- `-m value` – value of the constant **M**, an integer from 1 to 12341234 in base 10, optional, default is 131.  
- `-f file` – name of the file containing server messages with polynomial coefficients (see the description of the `COEFF` message), **mandatory**.

The server listens on the specified port for **TCP connections** from clients.  
- If the port number is 0, the server chooses any available port.  
- Connections should be possible over both **IPv6** and **IPv4**.  
- If the server machine cannot use IPv6, IPv4 communication should still be possible.  

---

## Client

The client is launched with the command `approx-client` and the following parameters:

- `-u player_id` – player identifier consisting of digits and English letters (uppercase and lowercase), **mandatory**.  
- `-s server` – server address or name, **mandatory**.  
- `-p port` – server port, an integer from 1 to 65535 in base 10, **mandatory**.  
- `-4` – force communication with the server over IPv4, optional.  
- `-6` – force communication with the server over IPv6, optional.  
- `-a` – select client strategy type (see section “Client Strategy”), optional.  

If both `-4` and `-6` are provided, or neither is provided, the client should choose the protocol version based on the **first IP address assigned to the server** (see `getaddrinfo`).  

Parameters can be provided in **any order**.  
The program should behave **reasonably** if a parameter is provided multiple times.