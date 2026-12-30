PART A- everything i did

# Part A - Getting Started with Docker

## Environment Setup

- OS: Ubuntu 26.04.1 LTS
- Docker: 29.1.3
- Docker Compose: 2.40.3

Started by checking whether Docker and Docker Compose were installed properly.

```bash
docker --version
docker compose version
sudo docker ps -a
```

## 1. Running the Hello World Container

First, ran the basic Docker test:

```bash
sudo docker run hello-world
```

Docker downloaded the image and created a container from it. It printed a message confirming that Docker was working.

One thing I noticed was that the container showed `Exited (0)` afterwards. This is because the program had finished executing. Docker doesn't automatically delete a container just because it stops.

Also tried:

```bash
sudo docker ps
sudo docker ps -a
```

`docker ps` shows running containers, whereas `docker ps -a` also shows containers that have already stopped.

## 2. Running a Web Server

Next, tried running Nginx inside a container.

```bash
sudo docker run -d --name docker-web -p 8080:80 nginx:alpine
```

Opened `http://localhost:8080` in my browser and got the Nginx welcome page.

A few things I understood here:

- `-d` runs the container in the background.
- `--name` gives the container a name.
- `-p 8080:80` maps port 8080 on my machine to port 80 inside the container.

Checked the logs using:

```bash
sudo docker logs docker-web
```

Stopped and removed the container afterwards:

```bash
sudo docker stop docker-web
sudo docker rm docker-web
```

## 3. Building My Own Docker Image

Created a small Python application and wrote a Dockerfile for it.

### app.py

```python
print("Hello from my custom Docker image!")
```

### Dockerfile

```dockerfile
FROM python:3.12-slim

WORKDIR /app

COPY app.py .

CMD ["python", "app.py"]
```

Built and ran the image:

```bash
sudo docker build -t my-python-app:v1 .
sudo docker run --name python-demo my-python-app:v1
```

Then modified `app.py` and built another version:

```bash
sudo docker build -t my-python-app:v2 .
```

Ran both versions to compare their output:

```bash
sudo docker run --rm my-python-app:v1
sudo docker run --rm my-python-app:v2
```

This helped me understand that an image is essentially a snapshot of the application and its environment. Changing the source file doesn't automatically change an already-built image. I had to rebuild it to include the changes.

Also checked the available images using:

```bash
sudo docker images
```

## 4. Working with Bind Mounts

This part was about accessing files from my Ubuntu machine directly inside a container.

Created a directory and a text file:

```bash
mkdir -p shared
echo "Hello from my Ubuntu host!" > shared/hello.txt
```

Then mounted the directory inside an Ubuntu container:

```bash
sudo docker run --rm \
  --mount type=bind,source="$(pwd)/shared",target=/shared \
  ubuntu:24.04 \
  cat /shared/hello.txt
```

The container was able to read the file without me copying it into the image.

I also changed the contents of the file on Ubuntu and ran the command again. The updated contents appeared inside the container immediately.

This made the difference between copying files into an image and using a bind mount much clearer.

## 5. Docker Compose

Finally, tried using Docker Compose to manage more than one container together.

Created a `compose.yaml` file with two services.

### compose.yaml

```yaml
services:
  web:
    image: nginx:alpine
    ports:
      - "8081:80"

  client:
    image: curlimages/curl:latest
    command: sleep infinity
```

Started the services:

```bash
sudo docker compose up -d
```

Checked their status and logs:

```bash
sudo docker compose ps
sudo docker compose logs
sudo docker compose logs web
```

Opened `http://localhost:8081` and verified that Nginx was accessible.

### Testing communication between containers

Ran:
```bash
sudo docker compose exec client curl http://web
```

This returned the Nginx HTML page.

What I found interesting here was that I didn't have to enter the IP address of the web container. Docker Compose automatically creates a network for its services, and the services can communicate using their names.

Also, `sleep infinity` in the client service simply keeps its main process running, allowing me to execute commands inside it whenever needed.

Stopped and removed the setup using:

```bash
sudo docker compose down
```


