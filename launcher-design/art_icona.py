# The icon for the phone's home screen (iPhones round the corners by themselves)
import subprocess
open('/tmp/i.svg','w').write('''<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 512 512"><rect width="512" height="512" fill="#35104f"/>
<g fill="#e9d8ff"><circle cx="86" cy="96" r="7"/><circle cx="430" cy="84" r="10"/><circle cx="456" cy="250" r="6"/><circle cx="60" cy="300" r="8"/><circle cx="120" cy="440" r="6"/><circle cx="400" cy="440" r="8"/></g>
<circle cx="256" cy="256" r="128" fill="#ff7a4d"/><clipPath id="c"><circle cx="256" cy="256" r="128"/></clipPath><g clip-path="url(#c)"><circle cx="256" cy="256" r="128" fill="#e0552b"/><circle cx="222" cy="222" r="140" fill="#ff7a4d"/></g>
<path d="M150 318c-62 38-94 72-82 88 18 24 118-24 222-104S468 142 450 118c-12-16-56-6-120 22" fill="none" stroke="#ffd45c" stroke-width="26" stroke-linecap="round"/></svg>''')
import os
out=os.environ.get('OUT','../vm/system/base')+'/parents/icon.png'
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--window-size=512,700','--screenshot=/tmp/i.png','file:///tmp/i.svg'],stderr=subprocess.DEVNULL,check=True)
subprocess.run(['convert','/tmp/i.png','-crop','512x512+0+0','+repage','-colors','64',out],check=True)
