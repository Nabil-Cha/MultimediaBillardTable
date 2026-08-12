FROM python:3.11-slim

WORKDIR /app

# Install dependencies
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

# Copy application files
COPY udp_to_mqtt.py .

EXPOSE 5005/udp

CMD ["python", "udp_to_mqtt.py"]