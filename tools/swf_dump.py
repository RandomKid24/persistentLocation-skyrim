"""Lists the tags of a SWF (handles CWS/zlib), incl. sprite children. Usage: python3 tools/swf_dump.py file.swf
Use it to compare a mod SWF against a known good one (Modern Wait Menu, SkyUI)."""
import sys,zlib,struct
d=open(sys.argv[1],'rb').read()
print(d[:3],d[3])
if d[:3]==b'CWS': d=d[:8]+zlib.decompress(d[8:])
n=(d[8]>>3); p=8+(5+4*n+7)//8+4
names={0:'End',1:'ShowFrame',2:'DefineShape',9:'SetBG',12:'DoAction',26:'Place2',37:'EditText',39:'Sprite',45:'SoundStreamHead2',56:'ExportAssets',59:'DoInitAction',69:'FileAttr',70:'Place3',82:'DoABC',76:'Symbol',87:'BinaryData',88:'DefineFontName',48:'Font2',75:'Font3',34:'Button2',20:'Bitmap',21:'JPEG2',35:'JPEG3',36:'Lossless2',83:'Shape4',22:'Shape2',32:'Shape3',11:'Text',33:'Text2',14:'Sound',60:'VideoStream'}
def walk(p,end,ind=0):
  while p<end:
    h=struct.unpack_from('<H',d,p)[0];c=h>>6;l=h&63;p+=2
    if l==63:l=struct.unpack_from('<I',d,p)[0];p+=4
    b=d[p:p+l]
    extra=''
    if c in(56,76): extra=b[2:60]
    if c==12 or c==59: extra=f'len{l}'
    print(' '*ind,names.get(c,c),l,extra)
    if c==39: walk(p+4,p+l,ind+3)
    p+=l
    if c==0 and ind==0:break
walk(p,len(d))
