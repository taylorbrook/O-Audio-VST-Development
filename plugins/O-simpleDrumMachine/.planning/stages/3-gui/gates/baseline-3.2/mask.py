import re,sys
for line in open(sys.argv[1]):
    if re.match(r'(PASS|FAIL|WARN|INFO) (H22|H23|P9)\b', line):
        m=re.match(r'(\S+ \S+)(.*)', line); line=m.group(1)+re.sub(r'\d+(\.\d+)?','N',m.group(2))+'\n'
    line=re.sub(r'wall \d+(\.\d+)? ms','wall N ms',line)
    sys.stdout.write(line)
