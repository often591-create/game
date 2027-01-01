# Adds finished cities to the list the game reads (index5.txt on the branch maps).
#   python3 publish_towns.py <checkout of maps> <folder with city.zip and city.sum>
# A line: number, name, note, file, size, SHA-256, middle and box. See Towns.java.
import sys,os,shutil
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
from cities import CITIES
repo,new=sys.argv[1:3]
OLD=dict(taipei=1,tokyo=2,seoul=3,shanghai=4,hongkong=5,harbin=6,sayram=7,kumtag=8,hailar=9,fuji=10)
NEW=dict(kaohsiung=(11,'高雄','85 大樓、愛河、駁二、西子灣'),taichung=(12,'台中','國家歌劇院、逢甲夜市、七期'),beijing=(13,'北京','天安門、國貿、長安街、天壇'),guangzhou=(14,'廣州','廣州塔、珠江新城、沿江路'),
 shenzhen=(15,'深圳','深南大道、平安金融中心、羅湖'),chengdu=(16,'成都','天府廣場、春熙路、寬窄巷子'),xian=(17,'西安','鐘樓、古城牆、大雁塔'),wuhan=(18,'武漢','長江大橋、黃鶴樓、江漢關'),
 hangzhou=(19,'杭州','西湖、錢江新城、雷峰塔'),osaka=(20,'大阪','道頓堀、大阪城、通天閣'),busan=(21,'釜山','海雲台、廣安大橋、南浦洞'),
 tainan=(22,'台南','赤崁樓、安平、花園夜市'),hsinchu=(23,'新竹','東門城、巨城、科學園區'),kyoto=(24,'京都','祇園、二條城、金閣寺'),yokohama=(25,'橫濱','港未來、中華街、紅磚倉庫'),
 nagoya=(26,'名古屋','名古屋城、榮、大須'),fukuoka=(27,'福岡','博多、天神、福岡塔'),sapporo=(28,'札幌','雪地、大通公園、薄野'),incheon=(29,'仁川','中華街、月尾島、富平'),
 nanjing=(30,'南京','新街口、夫子廟、玄武湖'),suzhou=(31,'蘇州','觀前街、金雞湖、東方之門'),tianjin=(32,'天津','天津之眼、海河、五大道'),qingdao=(33,'青島','棧橋、五四廣場、八大關'),
 xiamen=(34,'廈門','環島路、中山路、廈門大學'),changsha=(35,'長沙','橘子洲、五一廣場、IFS'),kunming=(36,'昆明','翠湖、金馬碧雞坊'),dalian=(37,'大連','中山廣場、星海廣場、東港'),
 shenyang=(38,'瀋陽','故宮、中街、青年大街'),sanya=(39,'三亞','三亞灣、鹿回頭、鳳凰島'),lhasa=(40,'拉薩','布達拉宮、大昭寺、拉薩河'),macau=(41,'澳門','大三巴、新葡京、路氹'))
rows={}
for name in ('index4.txt','index5.txt'):
    p=f'{repo}/{name}'
    if os.path.exists(p):
        for l in open(p,encoding='utf-8'):
            v=l.rstrip('\n').split('\t')
            if len(v)>5:rows[int(v[0])]=v[:7]
box=lambda c:','.join(map(str,(*CITIES[c]['at'],*CITIES[c]['box'])))
for c,i in OLD.items():
    if i in rows:rows[i]=rows[i][:6]+[box(c)]
for c,(i,name,note) in NEW.items():
    if not os.path.exists(f'{new}/{c}.sum'):continue
    _,size,sha=open(f'{new}/{c}.sum').read().split()
    shutil.copy(f'{new}/{c}.zip',f'{repo}/{c}.zip');rows[i]=[str(i),name,note,f'{c}.zip',size,sha,box(c)]
open(f'{repo}/index5.txt','w',encoding='utf-8',newline='\n').write(''.join('\t'.join(rows[i])+'\n' for i in sorted(rows)))
print(len(rows),'cities')
