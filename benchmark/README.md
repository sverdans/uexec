# TCP echo

Median of successful runs per backend.

<table>
<thead><tr><th>Target rate<br>(msg/s)</th><th>Clients</th><th>Payload<br>(bytes)</th><th>Backend</th><th>Actual rate<br>(msg/s)</th><th>p50<br>(µs)</th><th>p99<br>(µs)</th><th>p99.9<br>(µs)</th><th>p99.99<br>(µs)</th><th>Graph</th></tr></thead>
<tbody>
<tr><td rowspan="3">100'000</td><td rowspan="3">100</td><td rowspan="3">1'024</td><td>uexec</td><td>100&#x27;000</td><td>7.30</td><td><strong>9.99</strong></td><td>20.15</td><td><strong>34.18</strong></td><td rowspan="3"><a href="graphs/rate_100000_clients_100_payload_1024.png"><img src="graphs/rate_100000_clients_100_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>100&#x27;000</td><td><strong>7.13</strong></td><td>10.13</td><td>19.61</td><td>44.14</td></tr>
<tr><td>asio_uring</td><td>100&#x27;000</td><td>7.37</td><td>10.14</td><td><strong>18.05</strong></td><td>35.30</td></tr>
<tr><td rowspan="3">100'000</td><td rowspan="3">1'000</td><td rowspan="3">1'024</td><td>uexec</td><td>100&#x27;000</td><td>8.54</td><td>14.84</td><td><strong>27.76</strong></td><td>39.36</td><td rowspan="3"><a href="graphs/rate_100000_clients_1000_payload_1024.png"><img src="graphs/rate_100000_clients_1000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>100&#x27;000</td><td><strong>8.36</strong></td><td><strong>14.58</strong></td><td>30.82</td><td><strong>38.24</strong></td></tr>
<tr><td>asio_uring</td><td>100&#x27;000</td><td>8.69</td><td>14.89</td><td>34.12</td><td>39.29</td></tr>
<tr><td rowspan="3">100'000</td><td rowspan="3">10'000</td><td rowspan="3">1'024</td><td>uexec</td><td>100&#x27;000</td><td>10.49</td><td>26.18</td><td><strong>36.94</strong></td><td>1244.33</td><td rowspan="3"><a href="graphs/rate_100000_clients_10000_payload_1024.png"><img src="graphs/rate_100000_clients_10000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>100&#x27;000</td><td><strong>10.28</strong></td><td><strong>24.09</strong></td><td>40.57</td><td><strong>188.20</strong></td></tr>
<tr><td>asio_uring</td><td>100&#x27;000</td><td>10.80</td><td>26.92</td><td>45.70</td><td>1193.04</td></tr>
<tr><td rowspan="3">500'000</td><td rowspan="3">100</td><td rowspan="3">1'024</td><td>uexec</td><td>500&#x27;000</td><td>8.59</td><td>14.53</td><td>19.03</td><td>26.14</td><td rowspan="3"><a href="graphs/rate_500000_clients_100_payload_1024.png"><img src="graphs/rate_500000_clients_100_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>500&#x27;000</td><td><strong>8.22</strong></td><td><strong>12.27</strong></td><td><strong>16.21</strong></td><td><strong>24.56</strong></td></tr>
<tr><td>asio_uring</td><td>500&#x27;000</td><td>10.27</td><td>16.61</td><td>22.76</td><td>134.85</td></tr>
<tr><td rowspan="3">500'000</td><td rowspan="3">1'000</td><td rowspan="3">1'024</td><td>uexec</td><td>500&#x27;000</td><td>11.79</td><td>18.03</td><td>26.96</td><td>78.48</td><td rowspan="3"><a href="graphs/rate_500000_clients_1000_payload_1024.png"><img src="graphs/rate_500000_clients_1000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>500&#x27;000</td><td><strong>11.58</strong></td><td><strong>17.32</strong></td><td><strong>25.65</strong></td><td><strong>48.42</strong></td></tr>
<tr><td>asio_uring</td><td>500&#x27;000</td><td>11.72</td><td>17.99</td><td>26.90</td><td>128.16</td></tr>
<tr><td rowspan="3">500'000</td><td rowspan="3">10'000</td><td rowspan="3">1'024</td><td>uexec</td><td>500&#x27;000</td><td>15.64</td><td>33719.05</td><td>36068.03</td><td>36514.99</td><td rowspan="3"><a href="graphs/rate_500000_clients_10000_payload_1024.png"><img src="graphs/rate_500000_clients_10000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>500&#x27;000</td><td><strong>14.71</strong></td><td><strong>208.46</strong></td><td><strong>238.34</strong></td><td><strong>491.39</strong></td></tr>
<tr><td>asio_uring</td><td>500&#x27;000</td><td>16.10</td><td>34056.90</td><td>35124.27</td><td>35359.99</td></tr>
<tr><td rowspan="3">1'000'000</td><td rowspan="3">100</td><td rowspan="3">1'024</td><td>uexec</td><td>1&#x27;000&#x27;000</td><td>10.13</td><td>16.15</td><td>20.91</td><td>29.71</td><td rowspan="3"><a href="graphs/rate_1000000_clients_100_payload_1024.png"><img src="graphs/rate_1000000_clients_100_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>1&#x27;000&#x27;000</td><td><strong>9.55</strong></td><td><strong>13.90</strong></td><td><strong>18.74</strong></td><td><strong>28.21</strong></td></tr>
<tr><td>asio_uring</td><td>1&#x27;000&#x27;000</td><td>10.18</td><td>17.45</td><td>26.55</td><td>155.47</td></tr>
<tr><td rowspan="3">1'000'000</td><td rowspan="3">1'000</td><td rowspan="3">1'024</td><td>uexec</td><td>1&#x27;000&#x27;000</td><td>15.25</td><td>22.98</td><td>36.86</td><td>2098.45</td><td rowspan="3"><a href="graphs/rate_1000000_clients_1000_payload_1024.png"><img src="graphs/rate_1000000_clients_1000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>1&#x27;000&#x27;000</td><td><strong>14.73</strong></td><td><strong>21.10</strong></td><td><strong>31.70</strong></td><td><strong>58.34</strong></td></tr>
<tr><td>asio_uring</td><td>1&#x27;000&#x27;000</td><td>15.24</td><td>22.77</td><td>33.08</td><td>1620.17</td></tr>
<tr><td rowspan="3">1'000'000</td><td rowspan="3">10'000</td><td rowspan="3">1'024</td><td>uexec</td><td>999&#x27;501</td><td>44946.77</td><td>46379.04</td><td>49387.33</td><td>51905.58</td><td rowspan="3"><a href="graphs/rate_1000000_clients_10000_payload_1024.png"><img src="graphs/rate_1000000_clients_10000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>1&#x27;000&#x27;000</td><td><strong>16.34</strong></td><td><strong>109.41</strong></td><td><strong>196.97</strong></td><td><strong>388.31</strong></td></tr>
<tr><td>asio_uring</td><td>999&#x27;473</td><td>54851.83</td><td>102176.47</td><td>106617.61</td><td>108132.12</td></tr>
<tr><td rowspan="3">2'000'000</td><td rowspan="3">100</td><td rowspan="3">1'024</td><td>uexec</td><td>2&#x27;000&#x27;000</td><td>12.61</td><td>20.71</td><td>34.48</td><td>48.35</td><td rowspan="3"><a href="graphs/rate_2000000_clients_100_payload_1024.png"><img src="graphs/rate_2000000_clients_100_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>2&#x27;000&#x27;000</td><td><strong>12.39</strong></td><td><strong>19.68</strong></td><td><strong>32.89</strong></td><td>47.94</td></tr>
<tr><td>asio_uring</td><td>2&#x27;000&#x27;000</td><td>12.50</td><td>20.73</td><td>34.20</td><td><strong>47.66</strong></td></tr>
<tr><td rowspan="3">2'000'000</td><td rowspan="3">1'000</td><td rowspan="3">1'024</td><td>uexec</td><td>1&#x27;999&#x27;999</td><td>23.47</td><td>40.35</td><td>56.70</td><td>9965.13</td><td rowspan="3"><a href="graphs/rate_2000000_clients_1000_payload_1024.png"><img src="graphs/rate_2000000_clients_1000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>1&#x27;999&#x27;999</td><td><strong>22.17</strong></td><td><strong>37.56</strong></td><td><strong>53.16</strong></td><td><strong>75.55</strong></td></tr>
<tr><td>asio_uring</td><td>1&#x27;999&#x27;999</td><td>23.62</td><td>40.79</td><td>57.30</td><td>9627.69</td></tr>
<tr><td rowspan="3">2'000'000</td><td rowspan="3">10'000</td><td rowspan="3">1'024</td><td>uexec</td><td>1&#x27;999&#x27;999</td><td>24.53</td><td>39071.21</td><td>107848.39</td><td>156391.79</td><td rowspan="3"><a href="graphs/rate_2000000_clients_10000_payload_1024.png"><img src="graphs/rate_2000000_clients_10000_payload_1024-preview.png" alt="Latency graph"></a></td></tr>
<tr><td>asio_epoll</td><td>1&#x27;999&#x27;999</td><td><strong>21.83</strong></td><td><strong>63.45</strong></td><td><strong>83.93</strong></td><td><strong>108.72</strong></td></tr>
<tr><td>asio_uring</td><td>1&#x27;999&#x27;999</td><td>24.79</td><td>39095.53</td><td>104429.88</td><td>111588.06</td></tr>
</tbody>
</table>
