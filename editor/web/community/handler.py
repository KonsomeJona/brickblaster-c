"""BrickBlaster public level library. Preserve the uploaded binary bytes exactly."""
import base64
import binascii
import datetime
import hashlib
import json
import os
import re
import secrets
import time

MAX_BYTES = 31200
ID = re.compile(r'^[0-9]{13}-[0-9a-f]{16}$')
NUMERIC_FIELDS = {'size', 'world', 'difficulty', 'levels'}


def label(value, maximum, field):
    if not isinstance(value, str):
        raise ValueError(field + ' est requis.')
    value = value.strip()
    if not value or len(value) > maximum or any(ord(c) < 32 or 127 <= ord(c) < 160 or 0xd800 <= ord(c) <= 0xdfff for c in value):
        raise ValueError(field + ' est vide, trop long ou contient un caractère invalide.')
    return value


def validate(payload):
    if not isinstance(payload, dict):
        raise ValueError('Requête invalide.')
    author = label(payload.get('author'), 40, 'Le pseudo')
    title = label(payload.get('title'), 100, 'Le titre')
    world, difficulty = payload.get('world', 0), payload.get('difficulty', 0)
    if type(world) is not int or world not in range(3) or type(difficulty) is not int or difficulty not in range(3):
        raise ValueError('Monde ou difficulté invalide.')
    encoded = payload.get('data')
    if not isinstance(encoded, str) or len(encoded) > 41600:
        raise ValueError('Choisissez un niveau de 390 octets ou un monde de 31 200 octets.')
    try:
        data = base64.b64decode(encoded, validate=True)
    except (ValueError, binascii.Error):
        raise ValueError('Données de niveau invalides.') from None
    if len(data) not in (390, 31200) or data[0] == 255:
        raise ValueError('Choisissez un niveau de 390 octets ou un monde de 31 200 octets.')
    count = 0
    for start in range(0, len(data), 390):
        block = data[start:start+390]
        if block[0] == 255:
            break
        # Blaster.inc: type mask 0x38; inactive bank slots keep their raw bytes.
        if any(byte and (byte == 255 or byte & 0x38 not in (0x08, 0x10, 0x18, 0x20)) for byte in block):
            raise ValueError('Le fichier contient un code de brique invalide.')
        count += 1
    filename = payload.get('filename', 'level')
    if not isinstance(filename, str):
        filename = 'level'
    filename = re.sub(r'[^a-zA-Z0-9_.-]', '_', filename.split('/')[-1].split('\\')[-1])[:72].lstrip('.')
    stem = re.sub(r'\.[^.]*$', '', filename) or 'level'
    filename = stem + ('.lvl' if len(data) == 390 else '.lv' + str(world))
    return {'author': author, 'title': title, 'filename': filename,
            'world': world, 'difficulty': difficulty, 'levels': count,
            'size': len(data), 'sha256': hashlib.sha256(data).hexdigest()}, data


def public_metadata(item):
    return {key: (int(value) if key in NUMERIC_FIELDS else value)
            for key, value in item.items() if key not in ('pk', 'sk')}


def response(status, value):
    return {'statusCode': status, 'headers': {'content-type': 'application/json; charset=utf-8',
            'cache-control': 'no-store'}, 'body': json.dumps(value, ensure_ascii=False)}


def handler(event, context):
    import boto3
    from boto3.dynamodb.types import TypeSerializer
    table_name = os.environ['TABLE_NAME']
    table = boto3.resource('dynamodb').Table(table_name)
    method = event.get('requestContext', {}).get('http', {}).get('method')
    path = event.get('rawPath', '')
    try:
        if method == 'POST' and path == '/levels':
            body = event.get('body') or ''
            if len(body) > 70000:
                return response(413, {'error': 'Le fichier dépasse la taille maximale.'})
            if event.get('isBase64Encoded'):
                body = base64.b64decode(body, validate=True).decode('utf-8')
            if len(body) > 50000:
                return response(413, {'error': 'Le fichier dépasse la taille maximale.'})
            metadata, data = validate(json.loads(body))
            identifier = str(int(time.time() * 1000)) + '-' + secrets.token_hex(8)
            metadata.update(id=identifier, created=datetime.datetime.now(datetime.timezone.utc).isoformat())
            public = dict(metadata, pk='PUBLIC', sk=identifier)
            content = {'pk': 'LEVEL#' + identifier, 'sk': 'DATA',
                       'data': base64.b64encode(data).decode(), 'filename': metadata['filename']}
            serializer = TypeSerializer()
            boto3.client('dynamodb').transact_write_items(TransactItems=[
                {'Put': {'TableName': table_name,
                         'Item': {key: serializer.serialize(value) for key, value in item.items()},
                         'ConditionExpression': 'attribute_not_exists(pk)'}}
                for item in (public, content)
            ])
            return response(201, metadata)
        if method == 'GET' and path == '/levels':
            cursor = (event.get('queryStringParameters') or {}).get('cursor', '')
            arguments = {'KeyConditionExpression': 'pk = :public',
                         'ExpressionAttributeValues': {':public': 'PUBLIC'},
                         'Limit': 30, 'ScanIndexForward': False, 'ConsistentRead': True}
            if cursor:
                if not ID.fullmatch(cursor):
                    raise ValueError('Page demandée invalide.')
                arguments['ExclusiveStartKey'] = {'pk': 'PUBLIC', 'sk': cursor}
            result = table.query(**arguments)
            levels = [public_metadata(item) for item in result.get('Items', [])]
            return response(200, {'levels': levels, 'cursor': result.get('LastEvaluatedKey', {}).get('sk')})
        if method == 'GET' and path.endswith('/metadata') and path.startswith('/levels/'):
            identifier = path[len('/levels/'):-len('/metadata')]
            if not ID.fullmatch(identifier):
                return response(404, {'error': 'Niveau introuvable.'})
            item = table.get_item(Key={'pk': 'PUBLIC', 'sk': identifier}, ConsistentRead=True).get('Item')
            if not item:
                return response(404, {'error': 'Niveau introuvable.'})
            return response(200, public_metadata(item))
        if method == 'GET' and path.startswith('/levels/'):
            identifier = path.removeprefix('/levels/')
            if not ID.fullmatch(identifier):
                return response(404, {'error': 'Niveau introuvable.'})
            item = table.get_item(Key={'pk': 'LEVEL#' + identifier, 'sk': 'DATA'}, ConsistentRead=True).get('Item')
            if not item:
                return response(404, {'error': 'Niveau introuvable.'})
            return {'statusCode': 200, 'isBase64Encoded': True, 'body': item['data'],
                    'headers': {'content-type': 'application/octet-stream',
                                'content-disposition': 'attachment; filename="' + item['filename'] + '"',
                                'x-content-type-options': 'nosniff', 'cache-control': 'public,max-age=3600'}}
        return response(404, {'error': 'Page introuvable.'})
    except (ValueError, UnicodeError, KeyError, TypeError, binascii.Error):
        # Validation messages are safe plain text, never a stack trace or storage detail.
        import sys
        error = sys.exc_info()[1]
        message = str(error) if type(error) is ValueError else 'Requête invalide.'
        return response(400, {'error': message[:180]})
    except Exception:
        return response(503, {'error': 'Le partage est temporairement indisponible. Réessayez dans un instant.'})
