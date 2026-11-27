# Resumo dos Resultados Experimentais

## Benchmark Comparativo (média das repetições)

| Perfil | N | Algoritmo | M | Tempo médio (ms) | Desvio (ms) | Comparações | Movimentações | Prof. Máx | Status |
|---|---:|---|---:|---:|---:|---:|---:|---:|---|
| aleatorio | 1000 | tradicional | 0 | 0.0393 | 0.0025 | 14,659.4 | 6,980.4 | 27 | OK |
| aleatorio | 1000 | hibrido | 50 | 0.0248 | 0.0007 | 15,929.6 | 13,246.2 | 16 | OK |
| aleatorio | 1000 | hibrido_mediana3 | 50 | 0.0254 | 0.0021 | 15,116.4 | 13,698.3 | 11 | OK |
| aleatorio | 5000 | tradicional | 0 | 0.2174 | 0.0059 | 88,305.3 | 43,182.3 | 31 | OK |
| aleatorio | 5000 | hibrido | 50 | 0.1530 | 0.0045 | 94,819.0 | 74,574.7 | 20 | OK |
| aleatorio | 5000 | hibrido_mediana3 | 50 | 0.1513 | 0.0026 | 90,502.0 | 76,751.2 | 17 | OK |
| aleatorio | 10000 | tradicional | 0 | 0.4627 | 0.0161 | 189,985.7 | 93,321.6 | 34 | OK |
| aleatorio | 10000 | hibrido | 50 | 0.3287 | 0.0046 | 203,005.1 | 156,368.9 | 25 | OK |
| aleatorio | 10000 | hibrido_mediana3 | 50 | 0.3348 | 0.0199 | 194,189.8 | 160,177.9 | 21 | OK |
| aleatorio | 50000 | tradicional | 0 | 2.5981 | 0.1250 | 1,092,068.9 | 548,116.5 | 39 | OK |
| aleatorio | 50000 | hibrido | 50 | 1.9587 | 0.0565 | 1,156,163.9 | 861,721.6 | 29 | OK |
| aleatorio | 50000 | hibrido_mediana3 | 50 | 1.9930 | 0.1098 | 1,105,681.3 | 880,845.4 | 26 | OK |
| ordenado | 1000 | tradicional | 0 | 0.0064 | 0.0004 | 10,975.0 | 0.0 | 11 | OK |
| ordenado | 1000 | hibrido | 50 | 0.0025 | 0.0002 | 5,999.0 | 1,936.0 | 6 | OK |
| ordenado | 1000 | hibrido_mediana3 | 50 | 0.0026 | 0.0002 | 6,061.0 | 1,936.0 | 6 | OK |
| ordenado | 5000 | tradicional | 0 | 0.0318 | 0.0003 | 66,807.0 | 0.0 | 14 | OK |
| ordenado | 5000 | hibrido | 50 | 0.0133 | 0.0004 | 39,999.0 | 9,744.0 | 8 | OK |
| ordenado | 5000 | hibrido_mediana3 | 50 | 0.0133 | 0.0003 | 40,253.0 | 9,744.0 | 8 | OK |
| ordenado | 10000 | tradicional | 0 | 0.0659 | 0.0019 | 143,615.0 | 0.0 | 15 | OK |
| ordenado | 10000 | hibrido | 50 | 0.0278 | 0.0004 | 89,999.0 | 19,488.0 | 9 | OK |
| ordenado | 10000 | hibrido_mediana3 | 50 | 0.0280 | 0.0007 | 90,509.0 | 19,488.0 | 9 | OK |
| ordenado | 50000 | tradicional | 0 | 0.3652 | 0.0183 | 834,463.0 | 0.0 | 17 | OK |
| ordenado | 50000 | hibrido | 50 | 0.1583 | 0.0079 | 549,999.0 | 97,952.0 | 11 | OK |
| ordenado | 50000 | hibrido_mediana3 | 50 | 0.1540 | 0.0072 | 552,045.0 | 97,952.0 | 11 | OK |
| inverso | 1000 | tradicional | 0 | 0.0068 | 0.0002 | 10,976.0 | 1,500.0 | 11 | OK |
| inverso | 1000 | hibrido | 50 | 0.0029 | 0.0001 | 6,000.0 | 3,436.0 | 6 | OK |
| inverso | 1000 | hibrido_mediana3 | 50 | 0.0029 | 0.0001 | 6,063.0 | 3,436.0 | 6 | OK |
| inverso | 5000 | tradicional | 0 | 0.0380 | 0.0048 | 66,808.0 | 7,500.0 | 14 | OK |
| inverso | 5000 | hibrido | 50 | 0.0179 | 0.0024 | 40,000.0 | 17,244.0 | 8 | OK |
| inverso | 5000 | hibrido_mediana3 | 50 | 0.0178 | 0.0027 | 40,255.0 | 17,244.0 | 8 | OK |
| inverso | 10000 | tradicional | 0 | 0.1001 | 0.0130 | 143,616.0 | 15,000.0 | 15 | OK |
| inverso | 10000 | hibrido | 50 | 0.0444 | 0.0044 | 90,000.0 | 34,488.0 | 9 | OK |
| inverso | 10000 | hibrido_mediana3 | 50 | 0.0489 | 0.0062 | 90,511.0 | 34,488.0 | 9 | OK |
| inverso | 50000 | tradicional | 0 | 0.4123 | 0.0894 | 834,464.0 | 75,000.0 | 17 | OK |
| inverso | 50000 | hibrido | 50 | 0.1840 | 0.0310 | 550,000.0 | 172,952.0 | 11 | OK |
| inverso | 50000 | hibrido_mediana3 | 50 | 0.1794 | 0.0242 | 552,047.0 | 172,952.0 | 11 | OK |
| repetidos | 1000 | tradicional | 0 | 0.0199 | 0.0011 | 12,478.3 | 11,838.9 | 18 | OK |
| repetidos | 1000 | hibrido | 50 | 0.0149 | 0.0006 | 7,775.9 | 7,914.1 | 10 | OK |
| repetidos | 1000 | hibrido_mediana3 | 50 | 0.0147 | 0.0009 | 7,733.7 | 7,962.2 | 9 | OK |
| repetidos | 5000 | tradicional | 0 | 0.0935 | 0.0029 | 74,592.6 | 76,417.2 | 21 | OK |
| repetidos | 5000 | hibrido | 50 | 0.0706 | 0.0023 | 46,563.6 | 51,068.5 | 14 | OK |
| repetidos | 5000 | hibrido_mediana3 | 50 | 0.0720 | 0.0015 | 45,410.1 | 51,299.2 | 14 | OK |
| repetidos | 10000 | tradicional | 0 | 0.1868 | 0.0057 | 158,959.7 | 167,932.8 | 22 | OK |
| repetidos | 10000 | hibrido | 50 | 0.1424 | 0.0043 | 101,674.5 | 115,671.5 | 14 | OK |
| repetidos | 10000 | hibrido_mediana3 | 50 | 0.1428 | 0.0049 | 102,066.8 | 115,864.9 | 17 | OK |
| repetidos | 50000 | tradicional | 0 | 0.9700 | 0.0186 | 902,184.0 | 1,014,668.4 | 26 | OK |
| repetidos | 50000 | hibrido | 50 | 0.7535 | 0.0228 | 610,673.8 | 747,109.0 | 18 | OK |
| repetidos | 50000 | hibrido_mediana3 | 50 | 0.7912 | 0.0865 | 609,263.2 | 748,860.8 | 18 | OK |
| pior_caso | 1000 | tradicional | 0 | 0.0990 | 0.0053 | 502,496.0 | 2,994.0 | 1000 | OK |
| pior_caso | 1000 | hibrido | 50 | 0.1003 | 0.0003 | 501,609.0 | 3,334.0 | 952 | OK |
| pior_caso | 1000 | hibrido_mediana3 | 50 | 0.0048 | 0.0009 | 9,072.0 | 6,892.0 | 9 | OK |
| pior_caso | 5000 | tradicional | 0 | 1.9692 | 0.0516 | 12,512,496.0 | 14,994.0 | 5000 | OK |
| pior_caso | 5000 | hibrido | 50 | 2.0064 | 0.0530 | 12,511,609.0 | 15,334.0 | 4952 | OK |
| pior_caso | 5000 | hibrido_mediana3 | 50 | 0.0240 | 0.0024 | 55,288.0 | 32,696.0 | 18 | OK |
| pior_caso | 10000 | tradicional | 0 | 7.6394 | 0.1076 | 50,024,996.0 | 29,994.0 | 10000 | OK |
| pior_caso | 10000 | hibrido | 50 | 7.7895 | 0.1264 | 50,024,109.0 | 30,334.0 | 9952 | OK |
| pior_caso | 10000 | hibrido_mediana3 | 50 | 0.0409 | 0.0010 | 111,458.0 | 58,224.0 | 12 | OK |
| pior_caso | 50000 | tradicional | 0 | 239.9487 | 83.1688 | 1,250,124,996.0 | 149,994.0 | 50000 | OK |
| pior_caso | 50000 | hibrido | 50 | 227.9578 | 52.7931 | 1,250,124,109.0 | 150,334.0 | 49952 | OK |
| pior_caso | 50000 | hibrido_mediana3 | 50 | 0.5114 | 0.3822 | 738,579.0 | 369,686.0 | 29 | OK |
