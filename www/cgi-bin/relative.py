with open("relative.txt", "r") as file:
    content = file.read()

print("Content-Type: text/plain")
print()
print(content, end="")
