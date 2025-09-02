import re

def to_array(ss):
    print('   ',len(ss)*2+2,end=',\n')
    print('    USB_DESCRIPTOR_TYPE_STRING,')
    for s in ss:
        print("    '"+s+"',", '0,')

with open('projects/bl618/usbtreeview/shanling.txt',encoding='utf-8') as f:
    i = 0
    while True:
        s =f.readline()
        if s:
            m = re.match('Language 0x0409          : "([\w ]+)"',s)
            if m:
                if i == 2:
                    to_array('1145141919810')
                to_array(m.group(1))
                #print(m.group(1))
                i+=1
        else:
            break
        


