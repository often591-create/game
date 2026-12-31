# The cities that real_city.py and real_rail.py can make: the point all metres are
# counted from, and the box around it (west, east, south, north). Its edges are
# whole tiles of 125 m. low: houses smaller than this (m2) stand wall to wall and
# are joined.
CITIES={
 'chongqing':dict(at=(106.5772,29.5575),box=(-9000,7000,-6500,6500)), # The monument in Jiefangbei.
 'taipei':dict(at=(121.5180,25.0478),box=(-4000,6500,-4500,5000)),    # Taipei Main Station.
 'tokyo':dict(at=(139.7671,35.6812),box=(-6500,4500,-5500,3750),low=220), # Tokyo Station.
 'seoul':dict(at=(126.9780,37.5663),box=(-5500,5500,-8500,2000)),     # Seoul City Hall.
}
