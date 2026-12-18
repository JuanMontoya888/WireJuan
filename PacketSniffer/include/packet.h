#ifndef PACKET_H
#define PACKET_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <variant>
#include <vector>
#include <QMetaType>
#include <QString>

class Packet
{
public:
    enum class IpVersion
    {
        Unknown = 0,
        IPv4 = 4,
        IPv6 = 6
    };

    // Estructura de IPv4 (campos en host byte order tras el parseo)
    struct IPv4
    {
        uint8_t ip_vhl = 0;   // Versión y longitud del encabezado (4 bits cada uno)
        uint8_t ip_tos = 0;   // Tipo de servicio
        uint16_t ip_len = 0;  // Longitud total (encabezado + datos)
        uint16_t ip_id = 0;   // Identificación
        uint16_t ip_off = 0;  // Flags y fragment offset
        uint8_t ip_ttl = 0;   // Tiempo de vida (TTL)
        uint8_t ip_p = 0;     // Protocolo (TCP, UDP, ICMP, etc.)
        uint16_t ip_sum = 0;  // Suma de verificación del encabezado
        uint32_t ip_src = 0;  // Dirección IP de origen
        uint32_t ip_dst = 0;  // Dirección IP de destino
    };

    // Estructura de IPv6
    struct IPv6
    {
        uint32_t ip_vtc_flow = 0;           // Versión (4 bits), Traffic Class (8 bits), Flow Label (20 bits)
        uint16_t ip_len = 0;                // Payload Length
        uint8_t ip_nh = 0;                  // Next Header (similar a protocolo en IPv4)
        uint8_t ip_hlim = 0;                // Hop Limit (similar a TTL en IPv4)
        std::array<uint8_t, 16> ip_src{};   // Dirección IPv6 de origen (network byte order)
        std::array<uint8_t, 16> ip_dst{};   // Dirección IPv6 de destino (network byte order)
    };

    // Constructores y destructor (Regla de Cero)
    Packet() = default;
    Packet(int id, IpVersion ipVersion, int sizePacket, int sizeData);
    ~Packet() = default;

    // Getters ---------------
    int getId() const;
    IpVersion getIpVersion() const;
    int getSizePacket() const;
    int getSizeData() const;
    int64_t getTimestampMs() const;
    QString getTimestampString() const;
    QString getSourceAddress() const;
    QString getDestinationAddress() const;
    QString getProtocolName() const;
    QString getIpVersionString() const;
    const std::vector<uint8_t> &getRawData() const;
    QString getRawDataHex() const;
    QString getRawDataCSV() const;

    // Getters para IPv4
    QString getIPv4Version() const;
    QString getIPv4HeaderLength() const;
    QString getIPv4Source() const;
    QString getIPv4Destination() const;
    QString getIPv4Protocol() const;
    QString getIPv4TTL() const;
    QString getIPv4Checksum() const;
    QString getIPv4TotalLength() const;
    QString getIPv4Identification() const;

    // Getters para IPv6
    QString getIPv6PayloadLength() const;
    QString getIPv6Source() const;
    QString getIPv6Destination() const;
    QString getIPv6Protocol() const;
    QString getIPv6HopLimit() const;
    QString getIPv6Version() const;

    // Métodos adicionales
    QString getPacketDetails() const;

    // Setters ---------------
    void setId(int id);
    void setIpVersion(IpVersion ipVersion);
    void setSizePacket(int sizePacket);
    void setSizeData(int sizeData);
    void setTimestampMs(int64_t timestampMs);
    void setRawData(const uint8_t *data, size_t dataSize);

    // Setters para asignar los structs completos (IPv4 o IPv6)
    void setIPv4Data(const IPv4 &ipv4Data);
    void setIPv6Data(const IPv6 &ipv6Data);

private:
    int m_id = 0;                                       // ID del paquete en la lista
    IpVersion m_ipVersion = IpVersion::Unknown;         // Versión de IP
    int m_sizePacket = 0;                               // Tamaño del paquete con cabecera
    int m_sizeData = 0;                                 // Tamaño de los datos capturados
    int64_t m_timestampMs = 0;                          // Marca de tiempo (ms desde epoch)
    std::vector<uint8_t> m_rawData;                     // Datos crudos del paquete
    std::variant<std::monostate, IPv4, IPv6> m_ipData;  // Cabecera IPv4 o IPv6
};

Q_DECLARE_METATYPE(Packet)

#endif // PACKET_H
