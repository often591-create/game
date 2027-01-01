# The cities that real_city.py and real_rail.py can make: the point all metres are
# counted from, and the box around it (west, east, south, north). Its edges are
# whole tiles of 125 m. low: houses smaller than this (m2) stand wall to wall and
# are joined. towers: x, z, radius cleared around it, half its width, height, its kind
# in Landmarks.h, what is lower than this stays (None: nothing stays), and degrees it is
# turned against the clock. The half width may be two, east and north. woods: whether the
# woods seen by satellite are added (as a rule where there are towers).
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
 'kaohsiung':dict(at=(120.3014,22.6273),box=(-5000,5500,-5000,5000),low=120,woods=False,
  towers=[(-128,-1738,52,27,362,9,55,19)]), # Formosa Boulevard.
 'taichung':dict(at=(120.6478,24.1628),box=(-5500,5500,-5000,5000),low=120,woods=False,
  towers=[(-740,14,45,(27,45),38,19,None,-32)]), # The City Hall.
 'beijing':dict(at=(116.3975,39.9087),box=(-5500,7500,-5000,4500),low=160,woods=False,
  towers=[(5357,311,40,31,528,10,None),(779,-2933,30,22,44,17,None)]), # Tiananmen.
 'guangzhou':dict(at=(113.3245,23.1065),box=(-7500,4500,-4500,5500),low=160,
  towers=[(-548,279,45,24,600,8,None)]), # Canton Tower.
 'shenzhen':dict(at=(114.0579,22.5431),box=(-5500,7500,-3500,4500),low=160,woods=False,
  towers=[(-776,-706,45,25,599,11,None)]), # The Civic Centre.
 'chengdu':dict(at=(104.0657,30.6574),box=(-5500,5500,-5500,4500),low=160,woods=False,
  towers=[(2521,808,45,14,339,2,12)]), # Tianfu Square.
 'xian':dict(at=(108.9423,34.2610),box=(-5500,5500,-5500,4500),low=160,woods=False,
  towers=[(4,1,24,17,36,14,None),(1576,-4568,16,16,66,12,None)]), # The Bell Tower.
 'wuhan':dict(at=(114.2900,30.5500),box=(-6500,6500,-4500,5500),low=160,woods=False,
  towers=[(676,-324,20,17,52,15,None,70),(-1430,889,25,13,221,4,None)]), # The river between Hankou and Wuchang.
 'hangzhou':dict(at=(120.1551,30.2600),box=(-5500,7500,-5000,4500),low=160,woods=False,
  towers=[(-970,-2895,32,22,72,13,None)]), # By West Lake.
 'osaka':dict(at=(135.5013,34.6687),box=(-6000,5000,-4500,5000),low=200,woods=False,
  towers=[(470,-1799,12,8,108,1,None,74),(1117,-2516,45,25,300,18,80,-13),(2248,2070,30,17,58,16,None,85)]), # Dotonbori. The first stands over a street in truth, here beside it.
 'busan':dict(at=(129.0590,35.1580),box=(-5000,10000,-7000,3500),low=120,woods=False,
  towers=[(-2436,-6287,24,9,120,20,None,27)]), # Seomyeon.
 'tainan':dict(at=(120.2050,23.0010),box=(-5000,5500,-5500,4500),low=120),
 'hsinchu':dict(at=(120.9716,24.8016),box=(-5000,5000,-4500,4500),low=120),
 'kyoto':dict(at=(135.7681,35.0036),box=(-5500,5000,-5000,5000),low=200),
 'yokohama':dict(at=(139.6300,35.4500),box=(-5000,5500,-5000,5000),low=200),
 'nagoya':dict(at=(136.9000,35.1700),box=(-5500,5500,-5000,5000),low=200),
 'fukuoka':dict(at=(130.4017,33.5902),box=(-5500,5500,-5000,5000),low=200),
 'sapporo':dict(at=(141.3545,43.0620),box=(-5500,5500,-4500,5000),low=200,ice=True),
 'incheon':dict(at=(126.7052,37.4563),box=(-7500,5000,-5000,4500),low=120),
 'nanjing':dict(at=(118.7969,32.0603),box=(-6000,5500,-5000,5000),low=160),
 'suzhou':dict(at=(120.6200,31.3000),box=(-5500,7500,-4500,4500),low=160),
 'tianjin':dict(at=(117.2000,39.1300),box=(-5500,5500,-5000,4500),low=160),
 'qingdao':dict(at=(120.3826,36.0671),box=(-6500,5500,-4000,5000),low=120),
 'xiamen':dict(at=(118.0894,24.4798),box=(-4500,7500,-5000,5000),low=120),
 'changsha':dict(at=(112.9820,28.1950),box=(-5000,5500,-4500,5500),low=160),
 'kunming':dict(at=(102.7123,25.0406),box=(-5500,5500,-4250,5000),low=160),
 'dalian':dict(at=(121.6300,38.9140),box=(-6000,5500,-5000,4500),low=160),
 'shenyang':dict(at=(123.4300,41.7960),box=(-5500,5500,-5000,4500),low=160),
 'sanya':dict(at=(109.5100,18.2500),box=(-7500,6500,-4500,5000),low=120),
 'lhasa':dict(at=(91.1172,29.6530),box=(-6500,5500,-3500,4000),low=120),
 'macau':dict(at=(113.5439,22.1970),box=(-3500,4500,-8000,3000),low=120),
}
