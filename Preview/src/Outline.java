package tw.neondrive;
// The shape of the land from India to Kamchatka, for the national map while it
// has no tiles. Made from Natural Earth's 1:50m land polygons (ne_50m_land,
// naturalearthdata.com), which are in the public domain: clipped, simplified,
// finest around Taiwan, Korea, Japan and the coast of China. Land only: it
// holds no borders, and the land runs on past any country.
// Rings are parted by spaces; a point is four signs, east then north, each in
// 1/30 degree from 60 E, 0 N, as two digits of base 57 that start at '#'.
final class Outline {
 private static final String DATA=
  "##CGZ2CGZ2B@YEBEXNANY6A;Y9@EXM@AXM?RWI?AWH>ZVR>WUW=RU4@&U@@SYDC'YOCGWLBWWPCDV4CATGB?U(B,N=B-JF?WK;?NK9?5KU?CKK?>KZ?9KI?-L6?:L4?-L:?DLY?CMR?&MB>YMV>=M9=MM.<BKX;-JX:7JB9WIY9EI@9>I&9CI&9PHW9KHV9OGS9)G885FC7XFB7LF>7JFZ77G?6F"+
  "GC66GA5[GF5[G;5@G&5>G$57FQ5<FG5:FG53F>56F@50F<5+F75-F954F$5&EU51F&56EZ56EV5@F&5LF#5NF+5UF$6%F#65ER67F#6>F.69F16<F*6DF'6VEX6XEQ6TEF7#E:6TE/6ZE57%E&7'E174E@78E47;E;7JE:7QE(7XE$7SDT8&DM7ZD@7[D'7SC.79C,7?C=7DCB7MC17MC17QCO86"+
  "CB8CC?8?C.8ABR8-B27XB%7FA;7EA478A770AA7)B$7$B)6SB%6HB/6BB=6CBL6RBZ6WC<6LC[6JCQ69CE6=C#63C&6-BY6,BW6$BP5[BI6&BG6$BM5YB35DB+56BL5%C%48C%4.C34'CC3MC=3JBT3VBE3QBY3SC=3?CC33C$2[BJ2WBS2YBW2TC12YCI2LC82ACD2ECF2ACE26C?2:C626C=21"+
  "C72'C;1VC-1WC(1NBZ1MC$1JBV1;BG1%B@1#B?1*B81)B@0TB40LB*0NB00HB90JB60>B908B30:B+09B+07B/03B-02B'03B#0*AT0'AU/ZA</UAC/NA1/BA0/<@Y/<@L/'@/.Z@&/$?U.W?O.[?L.T?C.T?C.M?8.P?;.S?-/,?'/&?..V?-.K>Z.F>Y.J>U.A>J.=>C.C>A.<>6.?>,.7=T.5"+
  "=F.,=A.0=:.$=@-Z=B-L=3-J=+.$=3.4='.;='.6<R.3<S.8<I.9<@.A<A.9<,.5;R.$;D.&;F-W;?-J;/-?;$-%;,,M;;,@<S*M<P(Z;3(9;@(';*(2;4'Y:C'A:K(488*+7F(<83&P9M%O:4#M8M$A8*&97,'67=)-6T+L6:,,5G+35$+;4V-03)/;2W.?2P.R1Q.91K.O1(-J-J+2-/'S+['8"+
  "*$+I)M.K(H-W'L.M(A/,'H/+&90=##07 @V&AB.%RA%$WB##>A>#DA2##<V##<[$$=Z#M>)$< MN8OMU8PMT8<N&8/N+7NMU7/MJ7-MF7'MG6AM:6'MC5QM75JM45@M$58M$5DM,5MM$5OLX5GLX5?LK5CLG56L?50L>5:LA5<L<5?L,5/KC5.KI54K@56K=53K;5=K351K=5*K=5'K-4[JY4IJS"+
  "4GJL4IJB4VJA5&JJ50J654I?5&I&5'HZ4QHN4XH64UH85)HC5)I95JIX5JJC5QJH5KJY5MK&5RK%6$K866K<6IKK6NK>6BKB69KH67L06ELA6WLO7&M#7=M+7TM)7[LZ8$M)8.M(8:M18?M58KM<8JM?8?MK8@MN8JMA8HMA8LME8S 6/%N:&#$7H#+5B%X NC?GNT>UNP>6OD<EO0<WNM<VN=<*"+
  "N[;:NW;0NR;@N=;DN.;-N';=N1<2N(<IN2=ZM[>@N'?'N<?*NA?8N6?C C,,PCB,GCK,MCP,JC5+%CD*9DF*2DL)FCY*5CY)YBW*2B=+=BS,CBV,M O*:0OD:*OX:6OQ9[OW9PP-9SOK9GO.9CNW96NQ9)N(9:MG93M79:M392ML9#M=9#M18RM*8RM,9&M$91M%9:M69FM59PMK9LMR9ON%::MX"+
  ":OM[:VN*:YNG:@ EM'WF%&QES&5ED&RE9%YD@'*CF&ID9'DDD'0E=(+ -@(,.@&S-W&+-=&E H=4JHM4JHH4@HS4@HV44HL4(HB3AH:3BH;3=H/35H13JH+3FH,3:GW3AH$3GGY3VH-4-H)4.H*43GZ4=GW4;GX44H$44H$4/GU41GL4+GI4:GS44GF4?H/4TH74R C).WC&.OC$.BBZ.CBU.OBM"+
  ".TBG/,BH/=BW/UC*0-C;04CC0/CE0+CB0'CB/WC;/IC5/.C2/( E,#AB>#)C*#KDE#<E2#V =P-A=S-7=N-4=H-,=C,T=7,K=',E<G,N<F-,<X-:<U-:<X-==:-C=G-@=I-E J+5%J35$J64QJ+4JJ%4?IN4GID4CI541I,45I)4EHW4BI04MI94YIA4TIL4WIM5$IW5' P8:;P?:7P&:'P%9[OZ"+
  ":$ EW4?ER4AEW4FF/4GF.4B FX1%FL0WFJ0OFF0MFM1&FS1%FX1+ L06WL-6WL.7%L57,L47%L77% GC1SG@1QG:1TGJ2$ GU3ZGR3ZGS4*GX4* J<5&J45&J>5- G-55G&57G-5; H-2XH&3#H-3# GA5(G=5(GC52 H73#H43$H:30 FR55FL53FK57 ET5(EQ5*EW5- G+42G24.G,4, B?0:"+
  "B;09B<0?B?0> G=4ZG;5'G?5& F$6TE[6PEX6U G743G547G84< DS/VDN/QDM/T H%4'GZ4(H(4) LR9+LQ9/LU90 I%4TI*4SI#4R GD4?G@4=GF4C E<0$E70$E80(";
 // Each ring as x,y,x,y… between 0 and 1 on the square map of the tiles.
 static final double[][] LAND=read();
 private static double[][] read(){
  String[] rings=DATA.split(" ");double[][] all=new double[rings.length][];
  for(int r=0;r<rings.length;r++){
   String s=rings[r];double[] q=all[r]=new double[s.length()/2];
   for(int i=0;i<q.length;i+=2){q[i]=WorldPicker.x(60+digits(s,i*2)/30.);q[i+1]=WorldPicker.y(digits(s,i*2+2)/30.);}
  }
  return all;
 }
 private static int digits(String s,int i){return (s.charAt(i)-35)*57+s.charAt(i+1)-35;}
}
