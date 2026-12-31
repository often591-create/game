# The cities that real_city.py and real_rail.py can make: the point all metres are
# counted from, and the box around it (west, east, south, north). Its edges are
# whole tiles of 125 m. low: houses smaller than this (m2) stand wall to wall and
# are joined. towers: x, z, radius cleared around it, half its width, height, its kind
# in Landmarks.h, and what is lower than this stays (None: nothing stays).
# bare: open country, so hills are kept as they are ('dry': no water either). dunes:
# height in metres of the sand waves laid over what is barren. ice: the water is
# frozen. tall: heights times this, for a mountain as one remembers it. village: low houses.
CITIES={
 'chongqing':dict(at=(106.5772,29.5575),box=(-9000,7000,-6500,6500)), # The monument in Jiefangbei.
 'taipei':dict(at=(121.5180,25.0478),box=(-4000,6500,-4500,5000),
  towers=[(4721,-1567,60,22,508,3,40)]), # Taipei Main Station.
 'tokyo':dict(at=(139.7671,35.6812),box=(-6500,4500,-5500,3750),low=220,
  towers=[(-1958,-2507,60,31,333,1,None),(3944,3198,45,26,634,2,None)]), # Tokyo Station.
 'seoul':dict(at=(126.9780,37.5663),box=(-5500,5500,-8500,2000),
  towers=[(901,-1669,45,13,237,4,None)]), # Seoul City Hall.
 'shanghai':dict(at=(121.4998,31.2397),box=(-6000,5500,-5500,4500),low=200,
  towers=[(-432,243,75,22,468,5,None),(140,-460,60,40,632,6,None),(308,-346,45,29,492,7,None)]), # The Oriental Pearl.
 'hongkong':dict(at=(114.1694,22.2900),box=(-6000,5000,-4500,4500),low=120), # Tsim Sha Tsui, off the Star Ferry.
 'harbin':dict(at=(126.6170,45.7740),box=(-5000,5500,-5500,4500),low=160,ice=True,
  towers=[(4445,-3092,70,22,336,2,None)]), # Zhongyang Street.
 'sayram':dict(at=(81.2300,44.5300),box=(-4875,10500,-6500,8500),bare=True), # The south-eastern shore of Sayram Lake.
 'kumtag':dict(at=(90.2130,42.8500),box=(-7000,7000,-7500,5500),bare='dry',dunes=16,village=True), # Shanshan, where the desert begins at the last street.
 'hailar':dict(at=(119.7400,49.2150),box=(-7000,7000,-6500,6500),bare=True), # Hailar, in the steppe of Hulunbuir.
 'fuji':dict(at=(138.7560,35.5000),box=(-6500,5500,-16750,3000),low=120,bare=True,village=True,tall=1.5), # Lake Kawaguchi, with the mountain to the south.
}
