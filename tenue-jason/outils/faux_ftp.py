# mini serveur FTP local d'essai (127.0.0.1:2199), imite ftpsrv. coupe=N : ferme envoi apres N octets
import socketserver,socket,os,sys
R=sys.argv[1]
class H(socketserver.StreamRequestHandler):
    def handle(s):
        w=lambda t:s.wfile.write((t+'\r\n').encode());w('220 faux');rest=0;rn=None;cwd='/'
        P=lambda a:R+(a if a.startswith('/') else cwd.rstrip('/')+'/'+a)
        while 1:
            l=s.rfile.readline().decode().strip()
            if not l:return
            c,_,a=l.partition(' ');c=c.upper()
            if c=='USER':w('230 ok')
            elif c=='PWD':w('257 "/"')
            elif c=='CWD':
                if os.path.isdir(P(a)):cwd=a if a.startswith('/') else cwd.rstrip('/')+'/'+a;w('250 ok')
                else:w('550 no')
            elif c=='TYPE':w('200 ok')
            elif c=='SIZE':w('213 %d'%os.path.getsize(P(a)) if os.path.isfile(P(a)) else '550 no')
            elif c in('EPSV','PASV'):
                ds=socket.socket();ds.bind(('127.0.0.1',0));ds.listen(1);q=ds.getsockname()[1];w(f'229 ok (|||{q}|)' if c=='EPSV' else f'227 ok (127,0,0,1,{q>>8},{q&255})')
            elif c=='REST':rest=int(a);w('350 ok')
            elif c=='MKD':
                try:os.mkdir(P(a));w('257 ok')
                except OSError:w('550 no')
            elif c=='RNFR':rn=P(a);w('350 ok' if os.path.exists(rn) else '550 no')
            elif c=='RNTO':
                try:os.rename(rn,P(a));w('250 ok')
                except OSError:w('550 no')
            elif c in('LIST','RETR','STOR','APPE'):
                f=P(a) if a and not a.startswith('-') else R+cwd
                if c=='RETR' and not os.path.isfile(f) or c in('STOR','APPE') and not os.path.isdir(os.path.dirname(f)):w('550 no');continue
                w('150 go');k,_=ds.accept();n=0
                try:
                    if c=='LIST':
                        for x in os.listdir(f) if os.path.isdir(f) else []:k.sendall(f'-rw-rw-rw- 1 0 0 {os.path.getsize(f+"/"+x)} Dec 26 12:00 {x}\r\n'.encode())
                    elif c=='RETR':
                        with open(f,'rb') as g:
                            g.seek(rest)
                            while b:=g.read(65536):k.sendall(b)
                    else:
                        cp=int(open(R+'/coupe').read()) if os.path.exists(R+'/coupe') else 1<<60
                        with open(f,'ab' if c=='APPE' else 'r+b' if rest and not os.path.exists(R+'/tronque') else 'wb') as g:
                            if rest and c=='STOR' and not os.path.exists(R+'/tronque'):g.seek(rest)
                            while b:=k.recv(65536):
                                g.write(b);n+=len(b)
                                if n>cp:raise OSError
                    k.close();w('226 ok')
                except OSError:k.close();w('426 coupe')
                rest=0
            elif c=='QUIT':w('221 bye');return
            else:w('502 non')
class S(socketserver.ThreadingTCPServer):allow_reuse_address=True;daemon_threads=True
S(('127.0.0.1',2199),H).serve_forever()
