# The cities that real_city.py and real_rail.py can make: the point all metres are
# counted from, and the box around it (west, east, south, north). Its edges are
# whole tiles of 125 m. low: houses smaller than this (m2) stand wall to wall and
# are joined. towers: x, z, radius cleared around it, half its width, height, its kind
# in Landmarks.h, and what is lower than this stays (None: nothing stays).
CITIES={
 'chongqing':dict(at=(106.5772,29.5575),box=(-9000,7000,-6500,6500)), # The monument in Jiefangbei.
 'taipei':dict(at=(121.5180,25.0478),box=(-4000,6500,-4500,5000),
  towers=[(4721,-1567,60,22,508,3,40)]), # Taipei Main Station.
 'tokyo':dict(at=(139.7671,35.6812),box=(-6500,4500,-5500,3750),low=220,
  towers=[(-1958,-2507,60,31,333,1,None),(3944,3198,45,26,634,2,None)]), # Tokyo Station.
 'seoul':dict(at=(126.9780,37.5663),box=(-5500,5500,-8500,2000),
  towers=[(901,-1669,45,13,237,4,None)]), # Seoul City Hall.
}
