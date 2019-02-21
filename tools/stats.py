import os
import datetime

f_date = datetime.date(2019, 1, 16)
todate = datetime.date.today()
delta = todate - f_date

directory = 'src'

lineno = 0
files = 0
for filename in os.listdir(directory):
    if filename.endswith(".cpp") or filename.endswith(".h"):
        files = files + 1
        with open("src/" + filename) as f:
            for i, l in enumerate(f):
                pass
        lineno = lineno + i + 1

print("Days since start of development: " + str(delta.days))
print("Lines: " + str(lineno))
print("Files: " + str(files))

input("Press Enter to continue...")